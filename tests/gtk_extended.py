#!/usr/bin/env python3
"""GTK-only follow-up: image decoding, JS allocation, media and feature policy."""
import argparse
import http.server
import json
import os
from pathlib import Path
import struct
import threading
import zlib
import engine_bench as bench

bench.VARIANTS.update({
    "serial-gc":{"JSC_useConcurrentGC":"false","JSC_numberOfGCMarkers":"1"},
    "serial-jit":{"JSC_useConcurrentJIT":"false"},
    "no-webgl":{"KAARNE_PROBE_NO_GL":"1"},
    "no-media":{"KAARNE_PROBE_NO_MEDIA":"1"},
    "no-both":{"KAARNE_PROBE_NO_GL":"1","KAARNE_PROBE_NO_MEDIA":"1"},
    # These are soft growth targets, not heap caps; JIT/Wasm remain enabled.
    "heap-mild":{"JSC_dumpOptions":"1","JSC_smallHeapGrowthFactor":"1.5","JSC_mediumHeapGrowthFactor":"1.3"},
    "heap-tight":{"JSC_dumpOptions":"1","JSC_smallHeapGrowthFactor":"1.25","JSC_mediumHeapGrowthFactor":"1.2","JSC_largeHeapGrowthFactor":"1.15"},
    # JSC heap heuristics otherwise see host physical RAM in a container.
    "ram-160":{"JSC_dumpOptions":"1","JSC_forceRAMSize":"167772160"},
    "heap-min":{"JSC_dumpOptions":"1","JSC_largeHeapSize":"8388608","JSC_mediumHeapSize":"2097152","JSC_smallHeapSize":"524288"},
    "ram-min-no-gl":{"JSC_dumpOptions":"1","JSC_forceRAMSize":"167772160","JSC_largeHeapSize":"8388608","JSC_mediumHeapSize":"2097152","JSC_smallHeapSize":"524288","KAARNE_PROBE_NO_GL":"1"},
    "heap-min-no-gl":{"JSC_dumpOptions":"1","JSC_largeHeapSize":"8388608","JSC_mediumHeapSize":"2097152","JSC_smallHeapSize":"524288","KAARNE_PROBE_NO_GL":"1"},
})

def png(index):
    width=height=1024
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    row=b"\0"+bytes((index*23,80,120))*width
    return b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,height,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(row*height))+chunk(b"IEND",b"")

# Generate once outside the measured fixture; server is included in cgroup accounting.
IMAGES=[png(i) for i in range(1,7)]
PAGES={
    "/images":b"""<script>
    window.fixtureReady=(async()=>{
      const imgs=await Promise.all(Array.from({length:6},async(_,i)=>{
        const img=new Image();img.src='/image-'+i+'.png';img.width=350;
        document.querySelector('article').append(img);await img.decode();return img;
      }));
      const c=document.createElement('canvas');c.width=c.height=1;
      const ctx=c.getContext('2d');
      for(let i=0;i<imgs.length;i++){
        ctx.drawImage(imgs[i],0,0,1,1);
        window.fixtureOK=window.fixtureOK&&imgs[i].naturalWidth===1024&&ctx.getImageData(0,0,1,1).data[0]===23*(i+1);
      }
    })().catch(()=>window.fixtureOK=false);
    </script>""",
    "/js":b"""<script>
    window.fixtureReady=(async()=>{
      let total=0;
      function build(n){const data=[];for(let i=0;i<n;i++)data.push({id:i,values:[i,i+1,i+2],label:'item-'+i});return data;}
      for(let r=0;r<8;r++){
        const batch=build(24000);
        for(const o of batch)total+=o.values[0];
        await new Promise(resolve=>setTimeout(resolve,0));
      }
      window.fixtureOK=window.fixtureOK&&total===8*24000*23999/2;
      document.querySelector('h1').textContent='JS allocation test';
    })().catch(()=>window.fixtureOK=false);
    </script>""",
    "/core-apis":b"""<script>
    window.fixtureReady=(async()=>{
      const check=(condition,name)=>{if(!condition)throw Error(name)};
      check(CSS.supports('display','grid')&&CSS.supports('display','flex'),'CSS');
      check(typeof fetch==='function'&&typeof WebSocket==='function','network');
      check(typeof Worker==='function'&&typeof indexedDB==='object','storage/worker');
      check(typeof SVGElement==='function','SVG');
      const audio=document.createElement('audio');
      const reader=location.search.includes('reader=1');
      if(!reader){
        check(typeof audio.canPlayType==='function','media');
        check(typeof AudioContext==='function','WebAudio');
      }
      const video=document.createElement('video');
      const plays=(element,types)=>typeof element.canPlayType==='function'&&types.some(type=>!!element.canPlayType(type));
      check(typeof navigator.serviceWorker==='object','service workers');
      const caps=[];
      for(const [name,present] of [
        ['rtc',typeof RTCPeerConnection==='function'],
        ['capture',!!(navigator.mediaDevices&&navigator.mediaDevices.getUserMedia)],
        ['notification',typeof Notification==='function'],
        ['webgpu',!!navigator.gpu],
        ['xr',!!navigator.xr],
        ['drm',typeof navigator.requestMediaKeySystemAccess==='function'],
        ['audio',plays(audio,['audio/mpeg','audio/wav','audio/ogg; codecs=opus'])],
        ['video',plays(video,['video/mp4','video/webm; codecs=vp8'])],
        ['webaudio',typeof AudioContext==='function'||typeof OfflineAudioContext==='function'],
        ['mediasource',typeof MediaSource==='function'],
        ['webcodecs',typeof VideoDecoder==='function'||typeof AudioDecoder==='function'||typeof VideoEncoder==='function'||typeof AudioEncoder==='function']
      ])caps.push(name+'='+Number(present));
      window.fixtureCaps=caps.join(',');
      if(location.search.includes('reader=1')){
        check(caps.every(s=>s.endsWith('=0')),'removed APIs exposed');
      }
    })().catch(e=>{console.error(e);window.fixtureOK=false});
    </script>""",
    "/no-media":b"""<script>
    window.fixtureReady=(async()=>{
      const audio=document.createElement('audio'),video=document.createElement('video');
      const plays=(e,types)=>typeof e.canPlayType==='function'&&types.some(t=>!!e.canPlayType(t));
      const caps={
        audio:plays(audio,['audio/mpeg','audio/wav','audio/ogg; codecs=opus']),
        video:plays(video,['video/mp4','video/webm; codecs=vp8']),
        webaudio:typeof AudioContext==='function'||typeof OfflineAudioContext==='function',
        rtc:typeof RTCPeerConnection==='function',
        capture:!!(navigator.mediaDevices&&navigator.mediaDevices.getUserMedia),
        mediasource:typeof MediaSource==='function',
        webcodecs:typeof VideoDecoder==='function'||typeof AudioDecoder==='function'||typeof VideoEncoder==='function'||typeof AudioEncoder==='function'
      };
      window.fixtureCaps=Object.entries(caps).map(([k,v])=>k+'='+Number(v)).join(',');
      // Stock engine: verify runtime restrictions, report residual MSE.
      // Reader engine: no media API may be present (separate strict VM gate).
      const strict=location.search.includes('reader=1');
      window.fixtureNotes=caps.mediasource?'MSE exposed':'MSE absent';
      const bad=Object.keys(caps).filter(k=>caps[k]&&(strict||k!=='mediasource'));
      if(typeof audio.play==='function'||typeof video.play==='function')bad.push('playback-method');
      if(bad.length)throw Error('media-enabled-'+bad.join('-'));
      // Images and canvas must remain usable on the media-free device.
      if(!document.createElement('canvas').getContext('2d'))throw Error('canvas-disabled');
    })().catch(e=>{window.fixtureOK=false;window.fixtureError=e.message;console.error(e)});
    </script>""",
    "/media":b"""<script>
    window.fixtureReady=(async()=>{
      const audio=document.createElement('audio'),video=document.createElement('video');
      const types=['audio/ogg; codecs=opus','video/webm; codecs=vp8','video/mp4; codecs=avc1.42E01E'];
      for(const type of types)(type.startsWith('audio')?audio:video).canPlayType(type);
      if(navigator.mediaCapabilities)await navigator.mediaCapabilities.decodingInfo({type:'file',audio:{contentType:'audio/ogg; codecs=opus',channels:'2',bitrate:64000,samplerate:48000}}).catch(()=>null);
      if(window.AudioContext){const ctx=new AudioContext();await ctx.close();}
    })().catch(()=>window.fixtureOK=false);
    </script>""",
}
LARGE_PAGE=b"""<script>
window.fixtureReady=(async()=>{
    const img=new Image();
    img.src=location.pathname+'/asset';
    img.width=360;
    document.querySelector('article').append(img);
    await img.decode();
    if(img.naturalWidth!==3072 || img.naturalHeight!==2048)throw Error('intrinsic size');
    await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));
    const c=document.createElement('canvas');c.width=c.height=1;
    const ctx=c.getContext('2d');
    const coords=[[768,512],[2304,512],[768,1536],[2304,1536]];
    const colors=[[224,32,48],[32,192,80],[48,64,224],[224,208,32]];
    function verify(){
      coords.forEach(([x,y],i)=>{
        ctx.drawImage(img,x,y,1,1,0,0,1,1);
        const p=ctx.getImageData(0,0,1,1).data;
        if(colors[i].some((v,j)=>Math.abs(v-p[j])>12))throw Error('source pixel');
      });
    }
    verify();
    img.width=3072;
    await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));
    verify();
    img.width=360;
})().catch(e=>{console.error(e);window.fixtureOK=false});
</script>"""
LARGE_FORMATS={"/large-jpeg":("jpg","image/jpeg"),"/large-webp":("webp","image/webp"),"/large-png":("png","image/png")}

class Server(bench.Server):
    def do_GET(self):
        html=bench.JS_ONLY_HTML if getattr(self.server,'js_only',False) else bench.HTML
        path=self.path.split('?',1)[0]
        if path in LARGE_FORMATS:
            data=html+LARGE_PAGE;mime='text/html; charset=utf-8'
        elif self.path.endswith('/asset') and self.path[:-6] in LARGE_FORMATS:
            ext,mime=LARGE_FORMATS[self.path[:-6]]
            data=(Path(os.environ.get('KAARNE_IMAGE_FIXTURES','/opt/kaarne-images'))/('large.'+ext)).read_bytes()
        elif path in PAGES:
            data=html+PAGES[path];mime="text/html; charset=utf-8"
        elif self.path.startswith("/image-") and self.path.endswith(".png"):
            try:data=IMAGES[int(self.path[7:-4])];mime="image/png"
            except (ValueError,IndexError):self.send_error(404);return
        else:return super().do_GET()
        self.send_response(200);self.send_header("Content-Type",mime);self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("binary")
    p.add_argument("--variant",required=True,choices=bench.VARIANTS)
    p.add_argument("--repeat",type=int,default=2)
    p.add_argument("--fixture",choices=("/","/heavy","/images","/js","/media","/features","/core-apis",*LARGE_FORMATS))
    p.add_argument("--repeat-index",type=int,default=1)
    p.add_argument("--js-only",action="store_true",help="diagnostic decoder/JS fixtures only, not full compatibility")
    args=p.parse_args()
    if os.geteuid()==0 or args.repeat<1 or args.repeat_index<1:p.error("regular user and positive repeat required")
    if args.js_only and args.fixture not in LARGE_FORMATS and args.fixture not in ('/images','/js','/core-apis'):
        p.error('--js-only requires an explicit decoder or JS fixture')
    failures=0
    with http.server.ThreadingHTTPServer(("127.0.0.1",0),Server) as server:
        server.js_only=args.js_only
        t=threading.Thread(target=server.serve_forever,daemon=True);t.start()
        try:
            for path in ((args.fixture,) if args.fixture else ("/","/heavy","/images","/js","/media","/features")):
                for rep in range(args.repeat_index,args.repeat_index+args.repeat):
                    label="probe-gtk:compact:"+path
                    try:
                        suffix='?reader=1' if path=='/core-apis' and os.environ.get('KAARNE_EXPECT_READER')=='1' else ''
                        bench.measure(args.binary,f"http://127.0.0.1:{server.server_port}{path}{suffix}","compact",758,944,4,label,args.variant,rep)
                    except Exception as exc:
                        failures+=1;print(json.dumps({"label":label,"variant":args.variant,"repeat":rep,"error":str(exc),"cgroup_after":bench.cgroup_state()}),flush=True)
        finally:server.shutdown();t.join()
    return int(bool(failures))
if __name__=="__main__":raise SystemExit(main())
