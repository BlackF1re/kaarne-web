#!/usr/bin/env python3
"""Render a loopback fixture using the real engine, with the sandbox enabled."""
import http.server
import os
import signal
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
from memory import sample, children

HTML = b"""<!doctype html><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>KW_STATIC</title>
<style>body{font:20px sans-serif}main{display:grid;color:black}
@font-face{font-family:fixture;src:url('/font.woff')} h1{font-family:fixture,sans-serif}</style>
<main><h1>Kaarne Web test</h1><img src="/pixel.svg" width="16" height="16"><input placeholder="Text input"></main>
<script>
(async () => {
 const repeat = location.pathname.endsWith('/repeat');
 if (!navigator.userAgent.includes("Mobile")) throw Error("mobile UA missing");
 const stored = localStorage.getItem('kaarne-test') === 'ok';
 const cookie = document.cookie.includes('kaarne-test=ok');
 if (!location.pathname.startsWith('/js-only/')) {
   const wasm = await WebAssembly.instantiate(new Uint8Array([0,97,115,109,1,0,0,0]));
   if (!wasm.instance) throw Error('Wasm failed');
 }
 if (repeat && (!stored || !cookie)) throw Error('profile did not persist');
 localStorage.setItem('kaarne-test','ok');
 document.cookie='kaarne-test=ok; Max-Age=3600; Path=/; SameSite=Lax';
 document.title = repeat ? 'KW_PROFILE_OK' : 'KW_RENDER_OK';
})().catch(e => { document.title='KW_FAIL'; document.body.textContent=e.message; });
</script>"""
REQUESTS = []
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        REQUESTS.append(self.path)
        if self.path == '/pixel.svg':
            payload = b'<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16"><rect width="16" height="16"/></svg>'
            mime = 'image/svg+xml'
        elif self.path == '/font.woff':
            payload = b'not a real font'
            mime = 'font/woff'
        else:
            payload = HTML
            mime = 'text/html; charset=utf-8'
        self.send_response(200)
        self.send_header('Content-Type',mime)
        self.send_header('Content-Length',str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)
    def log_message(self,*args):
        pass

def find_window(proc,title,timeout=90):
    until=time.monotonic()+timeout
    while time.monotonic()<until:
        if proc.poll() is not None:
            raise RuntimeError(f'browser exited: {proc.returncode}')
        found=subprocess.run(['xdotool','search','--onlyvisible','--name',title],capture_output=True,text=True)
        if found.returncode==0 and found.stdout.strip():
            return found.stdout.splitlines()[0]
        time.sleep(.25)
    raise RuntimeError(f'timed out waiting for {title}')

def key(wid,*keys):
    subprocess.run(['xdotool','windowfocus','--sync',wid],check=True,timeout=5)
    subprocess.run(['xdotool','key',*keys],check=True,timeout=5)

def run(browser,url,title,env,label,expect_web,restore=False):
    proc=subprocess.Popen([browser]+([url] if url else []),env=env)
    try:
        wid=find_window(proc,title)
        time.sleep(2)
        result=sample(proc.pid,label,5)
        if not result['complete']:
            raise RuntimeError('PSS sample incomplete')
        if not expect_web:
            maps=(Path('/proc')/str(proc.pid)/'maps').read_text()
            if 'libwebkit2gtk' in maps or 'libjavascriptcoregtk' in maps:
                raise RuntimeError('WebKit mapped in native start page')
        if restore:
            before=REQUESTS.count('/repeat')
            key(wid,'F5')
            until=time.monotonic()+30
            while REQUESTS.count('/repeat')==before and time.monotonic()<until:
                time.sleep(.25)
            if REQUESTS.count('/repeat')==before:
                raise RuntimeError('saved tab did not reload')
            wid=find_window(proc,'^KW_PROFILE_OK$')
            time.sleep(2)
            sample(proc.pid,'restored-session',3)
            expect_web=True
        key(wid,'ctrl+q')
        if expect_web:
            dialog=find_window(proc,'^Confirm action$',10)
            key(dialog,'alt+p')
        if proc.wait(timeout=20)!=0:
            raise RuntimeError('graceful browser shutdown failed')
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

def crash_recovery(browser,url,env):
    """Kill only the fixture's renderer, not a host or another browser."""
    with tempfile.TemporaryFile(mode='w+b') as log:
        proc=subprocess.Popen([browser,url+'/js-only/crash'],env=env,stderr=log)
        try:
            wid=find_window(proc,'^KW_RENDER_OK
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
)
            victims=[]
            for pid in children(proc.pid):
                try:
                    if (Path('/proc')/str(pid)/'comm').read_text().startswith('WebKitWebProc'):
                        victims.append(pid)
                except OSError:
                    pass
            if len(victims)!=1:
                raise RuntimeError(f'expected one fixture renderer, got {victims}')
            os.kill(victims[0],signal.SIGKILL)
            until=time.monotonic()+15
            while time.monotonic()<until:
                log.seek(0)
                if b'Web process terminated:' in log.read():
                    break
                if proc.poll() is not None:
                    raise RuntimeError('shell exited with renderer')
                time.sleep(.25)
            else:
                raise RuntimeError('renderer loss not reported')
            time.sleep(1)
            before=REQUESTS.count('/js-only/crash')
            key(wid,'F5')
            until=time.monotonic()+30
            while REQUESTS.count('/js-only/crash')==before and time.monotonic()<until:
                time.sleep(.25)
            if REQUESTS.count('/js-only/crash')==before:
                raise RuntimeError('retry did not reload fixture')
            find_window(proc,'^KW_RENDER_OK
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
)
            sample(proc.pid,'renderer-recovered',3)
            key(wid,'ctrl+q')
            dialog=find_window(proc,'^Confirm action
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,10)
            key(dialog,'alt+p')
            if proc.wait(timeout=20)!=0:
                raise RuntimeError('shutdown after retry failed')
            print('Renderer recovery: PASS',flush=True)
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill();proc.wait()

def profile(directory,name,settings=''):
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'lazy-session',False,restore=True)
                    crash_recovery(browser,url,profile(directory,'crash','EInk=true'))
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
)
            victims=[]
            for pid in children(proc.pid):
                try:
                    if (Path('/proc')/str(pid)/'comm').read_text().startswith('WebKitWebProc'):
                        victims.append(pid)
                except OSError:
                    pass
            if len(victims)!=1:
                raise RuntimeError(f'expected one fixture renderer, got {victims}')
            os.kill(victims[0],signal.SIGKILL)
            until=time.monotonic()+15
            while time.monotonic()<until:
                log.seek(0)
                if b'Web process terminated:' in log.read():
                    break
                if proc.poll() is not None:
                    raise RuntimeError('shell exited with renderer')
                time.sleep(.25)
            else:
                raise RuntimeError('renderer loss not reported')
            time.sleep(1)
            before=REQUESTS.count('/js-only/crash')
            key(wid,'F5')
            until=time.monotonic()+30
            while REQUESTS.count('/js-only/crash')==before and time.monotonic()<until:
                time.sleep(.25)
            if REQUESTS.count('/js-only/crash')==before:
                raise RuntimeError('retry did not reload fixture')
            find_window(proc,'^KW_RENDER_OK
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
)
            sample(proc.pid,'renderer-recovered',3)
            key(wid,'ctrl+q')
            dialog=find_window(proc,'^Confirm action
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,10)
            key(dialog,'alt+p')
            if proc.wait(timeout=20)!=0:
                raise RuntimeError('shutdown after retry failed')
            print('Renderer recovery: PASS',flush=True)
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill();proc.wait()

def profile(directory,name,settings=''):
    data=Path(directory)/name/'data'
    target=data/'kaarne-web'
    target.mkdir(parents=True)
    if settings:
        (target/'records.ini').write_text('[Settings]\n'+settings+'\n')
    return dict(os.environ,XDG_DATA_HOME=str(data),XDG_CACHE_HOME=str(Path(directory)/name/'cache'),GDK_BACKEND='x11')

def main():
    if os.geteuid()==0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser=str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else '/usr/bin/kaarne-web'
    mode=sys.argv[2] if len(sys.argv)>2 else 'all'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        with http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            url=f'http://127.0.0.1:{server.server_port}'
            try:
                if mode == 'arm-js':
                    env=profile(directory,'arm-js','EInk=true\nReduceMotion=true')
                    run(browser,None,'^New tab
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-native-start',False)
                    run(browser,url+'/js-only/first','^KW_RENDER_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-page',True)
                    run(browser,url+'/js-only/repeat','^KW_PROFILE_OK
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
,env,'arm-js-profile',True)
                if mode in ('all','desktop'):
                    env=profile(directory,'desktop')
                    run(browser,None,'^New tab$',env,'native-start',False)
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'desktop-page',True)
                    run(browser,url+'/repeat','^KW_PROFILE_OK$',env,'desktop-repeat',True)
                    run(browser,None,'^KW_PROFILE_OK$',env,'lazy-session',False,restore=True)
                if mode in ('all','eink'):
                    env=profile(directory,'eink','EInk=true\nReduceMotion=true')
                    run(browser,url+'/first','^KW_RENDER_OK$',env,'eink-page',True)
                    # Mobile + scripts + images + third-party scripts and frames; no fonts/media/WebGL.
                    env=profile(directory,'light','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1543')
                    before=REQUESTS.count('/font.woff')
                    run(browser,url+'/light','^KW_RENDER_OK$',env,'eink-light',True)
                    if REQUESTS.count('/font.woff')!=before:
                        raise RuntimeError('font filter did not block network request')
                    # Mobile only; the static title proves page JS did not execute.
                    env=profile(directory,'text','EInk=true\nReduceMotion=true\nContentVersion=2\nContent=1')
                    before=REQUESTS.count('/pixel.svg')
                    run(browser,url+'/text','^KW_STATIC$',env,'eink-text',True)
                    if REQUESTS.count('/pixel.svg')!=before:
                        raise RuntimeError('image filter did not block network request')
            finally:
                server.shutdown();thread.join()
    print('Runtime fixture: PASS')
if __name__=='__main__':
    main()
