#!/usr/bin/env python3
"""Compare trusted loopback fixtures with isolated profiles and process-tree PSS."""
import argparse
import http.server
import json
import os
import queue
import re
import signal
import subprocess
import tempfile
import threading
import time
from pathlib import Path
from memory import snapshot, mapping_breakdown

HTML = b"""<!doctype html><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1">
<title>Engine fixture</title>
<style>body{font:18px sans-serif;margin:16px}article{max-width:700px}canvas{width:128px;height:128px}</style>
<article><h1>Browser test</h1><p>Local document. Text, CSS and canvas.</p>
<input placeholder="Input"><canvas width=128 height=128></canvas></article>
<script>
const c=document.querySelector('canvas').getContext('2d');
c.fillStyle='#222';c.fillRect(0,0,128,128);
window.fixtureOK=(c.getImageData(10,10,1,1).data[0]===34 &&
  new WebAssembly.Instance(new WebAssembly.Module(new Uint8Array([0,97,115,109,1,0,0,0]))) instanceof WebAssembly.Instance);
</script>"""
# Only explicitly selected isolated diagnostic fixtures may omit Wasm.
# The default full-web compatibility gate never changes.
JS_ONLY_HTML=HTML.replace(
    b" &&\n  new WebAssembly.Instance(new WebAssembly.Module(new Uint8Array([0,97,115,109,1,0,0,0]))) instanceof WebAssembly.Instance",
    b"")
class Server(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path=="/fixture-data":
            payload=b'{"ok":true}'
            self.send_response(200);self.send_header("Content-Type","application/json");self.send_header("Content-Length",str(len(payload)));self.end_headers();self.wfile.write(payload);return
        if self.path not in ("/", "/dom", "/canvas", "/heavy", "/features"):
            self.send_error(404);return
        content=HTML
        if self.path in ("/dom","/heavy"):
            content+=b"""<script>
            for(let i=0;i<1500;i++){const p=document.createElement('p');p.textContent='Fixture text '+i;document.querySelector('article').append(p);}
            window.fixtureOK=window.fixtureOK && document.querySelectorAll('article p').length===1501;
            </script>"""
        if self.path in ("/canvas","/heavy"):
            content+=b"""<script>
            for(let i=0;i<6;i++){const c=document.createElement('canvas');c.width=768;c.height=768;
            const x=c.getContext('2d');x.fillStyle=i%2?'#ccc':'#555';x.fillRect(0,0,768,768);
            window.fixtureOK=window.fixtureOK && x.getImageData(1,1,1,1).data[0]===(i%2?204:85);
            document.querySelector('article').append(c);}
            </script>"""
        if self.path=="/features":
            content+=b"""<script>
            window.fixtureReady=(async()=>{
                const caps=[];
                try {
                    const result=await Promise.race([
                        (async()=>{
                            if(!(await (await fetch('/fixture-data')).json()).ok)throw Error('fetch');
                            caps.push('fetch');
                            const worker=new Worker(URL.createObjectURL(new Blob(['onmessage=e=>postMessage(e.data+1)'],{type:'text/javascript'})));
                            try{
                                const answer=await new Promise((resolve,reject)=>{worker.onmessage=e=>resolve(e.data);worker.onerror=reject;worker.postMessage(41);});
                                if(answer!==42)throw Error('worker');
                                caps.push('worker');
                            }finally{worker.terminate();}
                            localStorage.setItem('kw','ok');if(localStorage.getItem('kw')!=='ok')throw Error('storage');
                            caps.push('localStorage');
                            const db=await new Promise((resolve,reject)=>{const req=indexedDB.open('kw',1);req.onupgradeneeded=()=>req.result.createObjectStore('store');req.onsuccess=()=>resolve(req.result);req.onerror=reject;});
                            try{
                                const tx=db.transaction('store','readwrite');const store=tx.objectStore('store');
                                store.put(42,'key');
                                const value=await new Promise((resolve,reject)=>{const req=store.get('key');req.onsuccess=()=>resolve(req.result);req.onerror=reject;});
                                if(value!==42)throw Error('IDB');
                                caps.push('IndexedDB');
                            }finally{db.close();}
                            if(!CSS.supports('display','grid')||!CSS.supports('display','flex'))throw Error('CSS');
                            caps.push('CSS');
                            const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
                            svg.setAttribute('width','16');svg.setAttribute('height','16');
                            const rect=document.createElementNS(svg.namespaceURI,'rect');rect.setAttribute('width','16');rect.setAttribute('height','16');svg.append(rect);document.body.append(svg);
                            if(rect.getBBox().width!==16)throw Error('SVG');
                            caps.push('SVG');
                            const canvas=document.createElement('canvas');canvas.width=8;canvas.height=8;
                            const gl=canvas.getContext('webgl2')||canvas.getContext('webgl');
                            if(gl){
                                gl.clearColor(1,0,0,1);gl.clear(gl.COLOR_BUFFER_BIT);
                                const pixel=new Uint8Array(4);gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,pixel);
                                caps.push(pixel[0]===255?'WebGL-ok':'WebGL-fail');
                                const lose=gl.getExtension('WEBGL_lose_context');if(lose)lose.loseContext();
                            }else caps.push('WebGL-unavailable');
                            return true;
                        })(),new Promise((_,reject)=>setTimeout(()=>reject(Error('feature timeout')),15000))
                    ]);
                    window.fixtureOK=window.fixtureOK && result;
                }catch(e){window.fixtureOK=false;caps.push('error');console.error(e);}
                window.fixtureCaps=caps.join(',');
            })();
            </script>"""
        self.send_response(200);self.send_header("Content-Type","text/html; charset=utf-8")
        self.send_header("Content-Length",str(len(content)));self.end_headers();self.wfile.write(content)
    def log_message(self,*args): pass

VARIANTS={
    "baseline":{},
    "tight":{"KAARNE_PROBE_WEB_MB":"64","KAARNE_PROBE_NET_MB":"24"},
    "very-tight":{"KAARNE_PROBE_WEB_MB":"48","KAARNE_PROBE_NET_MB":"16"},
    "jsc1":{"JSC_numberOfGCMarkers":"1","JSC_numberOfBaselineCompilerThreads":"1","JSC_numberOfDFGCompilerThreads":"1","JSC_numberOfWasmCompilerThreads":"1"},
    "document-cache":{"KAARNE_PROBE_CACHE":"document"},
    "raster1":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1"},
    "mesa1":{"LP_NUM_THREADS":"1"},
    "canvas":{"KAARNE_PROBE_SOFTWARE_CANVAS":"1"},
    "combined":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1","KAARNE_PROBE_SOFTWARE_CANVAS":"1"},
    "raster-mesa":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1"},
    "shm":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1","WEBKIT_DMABUF_RENDERER_FORCE_SHM":"1"},
    "nogl":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1","GDK_GL":"disable"},
}
def cgroup_state():
    # Docker's cgroup namespace presents the job's cgroup at this root.
    root=Path('/sys/fs/cgroup')
    try:
        member=next(line[3:] for line in Path('/proc/self/cgroup').read_text().splitlines() if line.startswith('0::/'))
        candidate=root/member.lstrip('/')
        if candidate.is_dir():root=candidate
    except (OSError,StopIteration):pass
    result={}
    for name in ('memory.current','memory.peak','memory.max','memory.swap.current','memory.swap.max',
                 'memory.events','memory.stat','memory.pressure','cpu.stat','cpu.max','cpu.pressure'):
        try: result[name]=(root/name).read_text().strip()
        except OSError: pass
    return result

def measure(binary,url,profile,width,height,seconds,label,variant,repeat):
    before_cgroup=cgroup_state()
    with tempfile.TemporaryDirectory(prefix="kw-engine-") as directory:
        env=dict(os.environ,XDG_DATA_HOME=directory+"/data",XDG_CACHE_HOME=directory+"/cache",
                 XDG_CONFIG_HOME=directory+"/config",LIBGL_ALWAYS_SOFTWARE="1",
                 WEBKIT_SKIA_ENABLE_CPU_RENDERING="1")
        for key in {k for v in VARIANTS.values() for k in v}:
            env.pop(key,None)
        env.update(VARIANTS[variant])
        proc=subprocess.Popen([binary,url,profile,str(width),str(height)],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,bufsize=1)
        errors=[]
        def read_errors():
            for line in proc.stderr:
                if len(errors)<100:errors.append(line.strip())
        stderr_thread=threading.Thread(target=read_errors,daemon=True);stderr_thread.start()
        q=queue.Queue()
        def reader():
            for line in proc.stdout:q.put(line.strip())
        stdout_thread=threading.Thread(target=reader,daemon=True);stdout_thread.start()
        reports=[];ready=None;fixture=None;engine=None
        begin=time.monotonic();next_sample=begin; canvas=None
        try:
            while time.monotonic()-begin<100:
                now=time.monotonic()
                if now>=next_sample:
                    if proc.poll() is not None:raise RuntimeError(f"{label} exited {proc.returncode}: {' | '.join(errors[-8:])}")
                    reports.append(snapshot(proc.pid));next_sample=now+.05
                try: line=q.get(timeout=.02)
                except queue.Empty: continue
                if line.startswith("ENGINE "):engine=line
                if line.startswith("FIXTURE "):fixture=line
                if line.startswith("CANVAS "):canvas=line
                if line.startswith("READY "):ready=line;break
            if not ready or not fixture:raise RuntimeError(f"{label} never rendered: {engine} {fixture}")
            expected=f"FIXTURE PASS:{width}x{height}:1"
            caps=None
            if url.endswith('/features'):
                prefix=expected+':CAPS='
                if not fixture.startswith(prefix):raise RuntimeError(f"Feature fixture mismatch: {fixture}")
                caps=fixture[len(prefix):].split(',')
                if not set(('fetch','worker','localStorage','IndexedDB','CSS','SVG')).issubset(caps):
                    raise RuntimeError(f"Missing web functionality: {caps}")
                if 'WebGL-fail' in caps:raise RuntimeError('WebGL rendered incorrect pixels')
                if VARIANTS[variant].get("KAARNE_PROBE_NO_GL")=="1" and "WebGL-unavailable" not in caps:
                    raise RuntimeError("WebGL disable policy not effective")
            elif '/core-apis' in url:
                prefix=expected+':CAPS='
                if not fixture.startswith(prefix):raise RuntimeError(f"Core API fixture mismatch: {fixture}")
                caps=fixture[len(prefix):].split(',')
                names={item.split('=')[0] for item in caps}
                if names!={'rtc','capture','notification','webgpu','xr','drm','audio','video','webaudio','mediasource','webcodecs'}:
                    raise RuntimeError(f"Incomplete core capability report: {caps}")
                if 'reader=1' in url and any(not item.endswith('=0') for item in caps):
                    raise RuntimeError(f"Reader still exposes a removed API: {caps}")
            elif fixture != expected:raise RuntimeError(f"Viewport mismatch: {fixture}; expected {expected}")
            if "KAARNE_PROBE_SOFTWARE_CANVAS" in VARIANTS[variant] and not canvas:raise RuntimeError("Canvas change not confirmed")
            reports.append(snapshot(proc.pid))
            steady=[]
            for _ in range(seconds):
                steady.append(snapshot(proc.pid));time.sleep(1)
            if proc.poll() is not None:raise RuntimeError("Engine exited while sampling")
            mappings=mapping_breakdown(proc.pid)
            after_cgroup=cgroup_state()
            proc.send_signal(signal.SIGTERM)
            if proc.wait(timeout=15)!=0:raise RuntimeError("Engine shutdown failed")
            stderr_thread.join(timeout=3);stdout_thread.join(timeout=3)
            # dumpOptions=1 reports overridden values; environment alone is not
            # evidence that a JSC build accepted a tuning option.
            effective={}
            for key,value in VARIANTS[variant].items():
                if not key.startswith("JSC_") or key=="JSC_dumpOptions":continue
                pattern=r"\b"+re.escape(key[4:])+r"=([^\s]+)"
                matches=[m.group(1) for line in errors for m in re.finditer(pattern,line)]
                effective[key]=matches
            if VARIANTS[variant].get("JSC_dumpOptions")=="1":
                for key,values in effective.items():
                    expected_value=float(VARIANTS[variant][key])
                    try: verified=bool(values) and all(float(v)==expected_value for v in values)
                    except ValueError: verified=False
                    if not verified:raise RuntimeError(f"JSC option not confirmed: {key}={values}; {' | '.join(errors[-12:])}")
            result={"label":label,"variant":variant,"repeat":repeat,"canvas":canvas,"capabilities":caps,"env":VARIANTS[variant],"jsc_reported_options":effective,"stderr":errors,"engine":engine,"ready":ready,"fixture":fixture,"mappings":mappings,
                "median_steady_pss_kib":sorted(x["totals"]["Pss"] for x in steady)[len(steady)//2],
                "steady_cpu_ticks_delta":sum(max(0,p["cpu_ticks"]-next((q["cpu_ticks"] for q in steady[0]["processes"] if q["pid"]==p["pid"]),p["cpu_ticks"])) for p in steady[-1]["processes"]),
                "clock_ticks_per_second":os.sysconf("SC_CLK_TCK"),
                "architecture":os.uname().machine,"last":steady[-1],"cgroup_before":before_cgroup,"cgroup_after":after_cgroup,
                "peak_load_pss_kib":max(x["totals"]["Pss"] for x in reports),
                "peak_steady_pss_kib":max(x["totals"]["Pss"] for x in steady),
                "complete":not any(x["unreadable_or_exited"] for x in steady),
                "load_samples_complete":not any(x["unreadable_or_exited"] for x in reports)}
            print(json.dumps(result),flush=True)
            if not result["complete"]:raise RuntimeError("Incomplete steady PSS sample")
        finally:
            if proc.poll() is None:proc.kill();proc.wait()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("binaries",nargs="+")
    p.add_argument("--seconds",type=int,default=5)
    p.add_argument("--width",type=int,default=758)
    p.add_argument("--height",type=int,default=944)
    p.add_argument("--variant",choices=VARIANTS,default="baseline")
    p.add_argument("--repeat",type=int,default=1)
    p.add_argument("--profile",choices=("normal","compact","both"),default="both")
    p.add_argument("--fixtures",choices=("original","split","features","transport"),default="original")
    args=p.parse_args()
    if os.geteuid()==0 or args.seconds<1 or args.repeat<1:p.error("Run as regular user; positive sample duration required")
    failures=0
    with http.server.ThreadingHTTPServer(("127.0.0.1",0),Server) as server:
        t=threading.Thread(target=server.serve_forever,daemon=True);t.start()
        try:
            for binary in args.binaries:
                binary=str(Path(binary).resolve())
                for profile in (("normal","compact") if args.profile=="both" else (args.profile,)):
                    fixture_paths={"original":("/","/heavy"),"split":("/","/dom","/canvas","/heavy"),"features":("/features",),"transport":("/","/heavy","/features")}
                    for path in fixture_paths[args.fixtures]:
                        label=Path(binary).name+":"+profile+":"+path
                        for repeat in range(args.repeat):
                            try:
                                measure(binary,f"http://127.0.0.1:{server.server_port}{path}",profile,args.width,args.height,args.seconds,label,args.variant,repeat+1)
                            except (RuntimeError,OSError,subprocess.TimeoutExpired) as exc:
                                failures+=1
                                print(json.dumps({"label":label,"variant":args.variant,"repeat":repeat+1,"error":str(exc),"cgroup_after":cgroup_state()}),flush=True)
        finally:server.shutdown();t.join()
    if failures:raise SystemExit(1)
if __name__=="__main__":main()
