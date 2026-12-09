#!/usr/bin/env python3
"""Exercise the installed browser (not a probe) in one fresh resource cgroup."""
import argparse
import http.server
import json
import os
from pathlib import Path
import tempfile
import threading

import engine_bench as bench
import gtk_extended as extended
import smoke

FIXTURES=("/", *[path for path in extended.PAGES if path not in ('/media','/core-apis')], *extended.LARGE_FORMATS)
MARKER=b"""<script>
(async()=>{
 try {
    if(window.fixtureReady)await window.fixtureReady;
    await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));
    document.title=window.fixtureOK===true?'KW_PRODUCT_OK'+(window.fixtureNotes?': '+window.fixtureNotes:''):'KW_PRODUCT_FAIL: '+(window.fixtureError||'fixture assertion');
 }catch(e){document.title='KW_PRODUCT_FAIL: '+e.message;console.error(e);}
})();
</script>"""

class Server(extended.Server):
    def do_GET(self):
        if self.path in FIXTURES:
            if self.path in extended.LARGE_FORMATS:
                body=bench.HTML+extended.LARGE_PAGE
            else:
                body=bench.HTML+extended.PAGES.get(self.path,b"")
            data=body+MARKER
            self.send_response(200)
            self.send_header("Content-Type","text/html; charset=utf-8")
            self.send_header("Cache-Control","no-store")
            self.send_header("Content-Length",str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        else:
            super().do_GET()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("browser")
    parser.add_argument("--fixture",choices=FIXTURES,required=True)
    parser.add_argument("--heap",choices=("stock","compact"),required=True)
    args=parser.parse_args()
    if os.geteuid()==0 or not os.environ.get("DISPLAY"):
        parser.error("regular desktop user required")
    before=bench.cgroup_state()
    error=None
    with tempfile.TemporaryDirectory(prefix="kw-product-") as directory:
        env=smoke.profile(directory,"product","EInk=true\nReduceMotion=true")
        env.update(KAARNE_WEB_MEMORY_PROFILE="compact",KAARNE_WEB_RENDER_PROFILE="single-worker")
        for key in ("JSC_largeHeapSize","JSC_mediumHeapSize","JSC_smallHeapSize","JSC_forceRAMSize","KAARNE_WEB_JSC_PROFILE"):
            env.pop(key,None)
        if args.heap=="compact":env["KAARNE_WEB_JSC_PROFILE"]="compact"
        with http.server.ThreadingHTTPServer(("127.0.0.1",0),Server) as server:
            t=threading.Thread(target=server.serve_forever,daemon=True);t.start()
            try:
                smoke.run(str(Path(args.browser).resolve()),
                          f"http://127.0.0.1:{server.server_port}{args.fixture}",
                          "^KW_PRODUCT_OK(: MSE (exposed|absent))?$",env,"product:"+args.fixture,True)
            except Exception as exc:
                error=str(exc)
            finally:
                server.shutdown();t.join()
    after=bench.cgroup_state()
    def oom(state):
        values=dict(line.split() for line in state.get("memory.events","").splitlines())
        return int(values.get("oom_kill","0"))
    if oom(after)>oom(before):
        error=error or "cgroup OOM kill recorded"
    print(json.dumps({"fixture":args.fixture,"heap":args.heap,"error":error,
                      "cgroup_before":before,"cgroup_after":after}),flush=True)
    return int(error is not None)

if __name__=="__main__":
    raise SystemExit(main())
