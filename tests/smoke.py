#!/usr/bin/env python3
"""Run under a normal user session or dbus-run-session / xvfb-run."""
import http.server
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
from memory import sample

HTML = b"""<!doctype html><meta charset="utf-8"><title>Loading</title>
<style>body{font:20px sans-serif}main{display:grid;color:black}</style>
<main><h1>Kaarne Web test</h1><input placeholder="Text input"></main>
<script>
(async () => {
 const repeat = location.pathname === '/repeat';
 if (!navigator.userAgent.includes("Mobile")) throw Error("mobile UA missing");
 const stored = localStorage.getItem('kaarne-test') === 'ok';
 const cookie = document.cookie.includes('kaarne-test=ok');
 const wasm = await WebAssembly.instantiate(new Uint8Array([0,97,115,109,1,0,0,0]));
 if (!wasm.instance) throw Error('Wasm failed');
 if (repeat && (!stored || !cookie)) throw Error('profile did not persist');
 localStorage.setItem('kaarne-test','ok');
 document.cookie='kaarne-test=ok; Max-Age=3600; Path=/; SameSite=Lax';
 document.title = repeat ? 'KW_PROFILE_OK' : 'KW_RENDER_OK';
})().catch(e => { document.title='KW_FAIL'; document.body.textContent=e.message; });
</script>"""

class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(HTML)))
        self.end_headers()
        self.wfile.write(HTML)
    def log_message(self, *args):
        pass

def run(browser, url, title, env):
    proc = subprocess.Popen([browser] + ([url] if url else []), env=env)
    try:
        deadline = time.monotonic() + 90
        while time.monotonic() < deadline:
            if proc.poll() is not None:
                raise RuntimeError(f'browser exited: {proc.returncode}')
            found = subprocess.run(['xdotool','search','--onlyvisible','--name',title],
                                   capture_output=True, text=True)
            if found.returncode == 0 and found.stdout.strip():
                wid = found.stdout.splitlines()[0]
                # Allow the engine to commit persistent data before graceful exit.
                time.sleep(2)
                sample(proc.pid, title, 5)
                subprocess.run(['xdotool','windowfocus','--sync',wid],check=True,timeout=5)
                subprocess.run(['xdotool','key','ctrl+q'],check=True,timeout=5)
                if url:
                    # The browser explicitly confirms quitting loaded tabs.
                    dialog = subprocess.check_output(['xdotool','search','--sync','--onlyvisible','--name','^Confirm action
                if proc.wait(timeout=20) != 0:
                    raise RuntimeError('graceful browser shutdown failed')
                return
            time.sleep(.25)
        raise RuntimeError(f'timed out waiting for {title}')
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

def main():
    if os.geteuid() == 0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser = str(Path(sys.argv[1]).resolve()) if len(sys.argv) > 1 else '/usr/bin/kaarne-web'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        env = dict(os.environ, XDG_DATA_HOME=directory+'/data',
                   XDG_CACHE_HOME=directory+'/cache', GDK_BACKEND='x11')
        # Use an isolated D-Bus session so no existing browser is activated.
        with http.server.ThreadingHTTPServer(('127.0.0.1',0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever,daemon=True)
            thread.start()
            url = f'http://127.0.0.1:{server.server_port}'
            try:
                run(browser,None,'^New tab$',env)
                run(browser,url+'/first','KW_RENDER_OK',env)
                run(browser,url+'/repeat','KW_PROFILE_OK',env)
            finally:
                server.shutdown()
                thread.join()
    print('HTML, JavaScript, WebAssembly, cookies and localStorage: PASS')

if __name__ == '__main__':
    main()
],text=True,timeout=10).splitlines()[0]
                    subprocess.run(['xdotool','windowfocus','--sync',dialog],check=True,timeout=5)
                    subprocess.run(['xdotool','key','alt+p'],check=True,timeout=5)
                if proc.wait(timeout=20) != 0:
                    raise RuntimeError('graceful browser shutdown failed')
                return
            time.sleep(.25)
        raise RuntimeError(f'timed out waiting for {title}')
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

def main():
    if os.geteuid() == 0 or not os.environ.get('DISPLAY'):
        raise SystemExit('Run as a regular user in an X11 session')
    browser = str(Path(sys.argv[1]).resolve()) if len(sys.argv) > 1 else '/usr/bin/kaarne-web'
    with tempfile.TemporaryDirectory(prefix='kaarne-smoke-') as directory:
        env = dict(os.environ, XDG_DATA_HOME=directory+'/data',
                   XDG_CACHE_HOME=directory+'/cache', GDK_BACKEND='x11')
        # Use an isolated D-Bus session so no existing browser is activated.
        with http.server.ThreadingHTTPServer(('127.0.0.1',0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever,daemon=True)
            thread.start()
            url = f'http://127.0.0.1:{server.server_port}'
            try:
                run(browser,None,'^New tab$',env)
                run(browser,url+'/first','KW_RENDER_OK',env)
                run(browser,url+'/repeat','KW_PROFILE_OK',env)
            finally:
                server.shutdown()
                thread.join()
    print('HTML, JavaScript, WebAssembly, cookies and localStorage: PASS')

if __name__ == '__main__':
    main()
