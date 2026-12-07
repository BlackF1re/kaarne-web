# Testing

CI compiles the shell, runs address parsing tests and validates desktop metadata on Debian amd64, arm64 and armhf. The Cortex-A8 build also exercises the tuned flags. CI does not certify rendering or performance.

## Local rendering smoke test

Install Python 3, xdotool, dbus and xvfb. Run as a regular user:

```sh
make
dbus-run-session -- xvfb-run -a python3 tests/smoke.py build/generic/kaarne-web
```

The test uses an isolated profile and a loopback HTTP server. It verifies that the engine executes JavaScript and WebAssembly, then closes and reopens the browser to verify persistent cookies and localStorage. It never disables the WebKit sandbox. On systems where Xvfb or namespace sandboxing is unavailable, run in a supported X11 session. This is an optional runtime test, not part of the package compilation check.

## Desktop and device acceptance

Run as a regular user on the intended display server. Check navigation, CSS, JavaScript, WebAssembly, cookies, local storage, file upload/download, popup login, zoom, search, tabs and recovery after renderer termination. Check invalid TLS rejection and that the sandbox starts without exceptions. Do not disable the sandbox or TLS checks. Verify E Ink mode, touch keyboard, page scrolling, orientation changes and sleep/resume. On a 16-bit X visual verify rendering; test 24-bit separately if needed.

Use the same cold/warm local test page and representative live sites on each build. Record engine version, compiler flags, first useful paint, tap-to-visible-frame latency, total process PSS, peak memory, swap and idle CPU. On 256 MiB devices also inspect MemAvailable, zram and OOM logs. Use the normal graphical session; measure the baseline without the browser. The live-view limit is not a process or total memory limit.

Compare generic and Cortex-A8 builds with the same WebKitGTK version. Compare -Os and -O2 and LTO before claiming a speedup. Compiler flags tune only the application shell, not the installed engine. Optimize engine and renderer only after measuring a reproducible bottleneck.

No hardware qualification has been completed. Extensions, password management, private browsing, durable tab sessions and a full download manager are not implemented.

## Content and tab policy

New tabs inherit the global content policy (mobile UA, scripts/images/media enabled and autoplay blocked by default). Page options affect the current tab; applying changes reloads the page. A mobile UA is a request hint, not a guarantee of mobile markup or viewport emulation. Engine/build limitations, site behavior and media codecs still apply. Blank tabs use GTK only, with lazy WebKit context creation. When a page needs a slot, the least recently used eligible background view can be unloaded only after explicit confirmation. Pinned tabs, loading tabs, active capture/audio and downloads are excluded. Session history, layout zoom and (where supported) visual magnification are retained in memory; live JavaScript, unsaved forms and exact scroll position are not guaranteed. Native pinch behavior is supplied by WebKit and requires physical testing. Never disable the sandbox or TLS validation.
