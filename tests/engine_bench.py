#!/usr/bin/env python3
"""Compare trusted loopback fixtures with isolated profiles and process-tree PSS."""
import argparse
import http.server
import json
import os
import queue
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
class Server(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path not in ("/", "/dom", "/canvas", "/heavy"):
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
        self.send_response(200);self.send_header("Content-Type","text/html; charset=utf-8")
        self.send_header("Content-Length",str(len(content)));self.end_headers();self.wfile.write(content)
    def log_message(self,*args): pass

VARIANTS={
    "baseline":{},
    "raster1":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1"},
    "mesa1":{"LP_NUM_THREADS":"1"},
    "canvas":{"KAARNE_PROBE_SOFTWARE_CANVAS":"1"},
    "combined":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1","KAARNE_PROBE_SOFTWARE_CANVAS":"1"},
    "raster-mesa":{"WEBKIT_SKIA_CPU_PAINTING_THREADS":"1","LP_NUM_THREADS":"1"},
}
def cgroup_state():
    # Docker's cgroup namespace presents the job's cgroup at this root.
    root=Path('/sys/fs/cgroup')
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
        threading.Thread(target=read_errors,daemon=True).start()
        q=queue.Queue()
        def reader():
            for line in proc.stdout:q.put(line.strip())
        threading.Thread(target=reader,daemon=True).start()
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
            if fixture != expected:raise RuntimeError(f"Viewport mismatch: {fixture}; expected {expected}")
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
            result={"label":label,"variant":variant,"repeat":repeat,"canvas":canvas,"env":VARIANTS[variant],"engine":engine,"ready":ready,"fixture":fixture,"mappings":mappings,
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
    p.add_argument("--fixtures",choices=("original","split"),default="original")
    args=p.parse_args()
    if os.geteuid()==0 or args.seconds<1 or args.repeat<1:p.error("Run as regular user; positive sample duration required")
    failures=0
    with http.server.ThreadingHTTPServer(("127.0.0.1",0),Server) as server:
        t=threading.Thread(target=server.serve_forever,daemon=True);t.start()
        try:
            for binary in args.binaries:
                binary=str(Path(binary).resolve())
                for profile in (("normal","compact") if args.profile=="both" else (args.profile,)):
                    for path in (("/","/dom","/canvas","/heavy") if args.fixtures=="split" else ("/","/heavy")):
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
