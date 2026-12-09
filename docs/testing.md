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

No hardware qualification has been completed. Private tabs and durable lazy sessions are implemented; explicit keyring operations and a session-local download list need additional acceptance tests. Extension support and a persistent/resumable download manager are not implemented.

## Content and tab policy

New tabs inherit the global content policy (mobile UA, scripts/images/media enabled and autoplay blocked by default). Page options affect the current tab; applying changes reloads the page. A mobile UA is a request hint, not a guarantee of mobile markup or viewport emulation. Engine/build limitations, site behavior and media codecs still apply. Blank tabs use GTK only, with lazy WebKit context creation. When a page needs a slot, the least recently used eligible background view can be unloaded only after explicit confirmation. Pinned tabs, loading tabs, active capture/audio and downloads are excluded. Session history, layout zoom and (where supported) visual magnification are retained in memory; live JavaScript, unsaved forms and exact scroll position are not guaranteed. Native pinch behavior is supplied by WebKit and requires physical testing. Never disable the sandbox or TLS validation.

## Memory sampling

```sh
python3 tests/memory.py PID --seconds 10 --label 'one page'
```

Use the browser PID (not a terminal or launcher). Repeat with native start page, one site, two sites, after unloading one, and after restoring it. The script samples the process tree and reports PSS, SwapPss, private dirty memory and system MemAvailable; incomplete samples are marked. Peak is the maximum sampled value, not an allocator high-water mark. The Ubuntu amd64 runtime CI smoke test records native start and local-page PSS. It is not representative of Cortex-A8, the physical E Ink display, or arbitrary websites. The sandbox remains enabled; a runner namespace failure is a test failure, not a reason to turn it off.


## Runtime results — build 12, commit e4f9843

Ubuntu 24.04 amd64, WebKitGTK 2.52.6, Xvfb 758 × 1024, local HTML fixture, sandbox enabled. PSS in MiB (KiB / 1024), final sample of five:

| Scenario | 24-bit | 16-bit |
| --- | ---: | ---: |
| Native start | 50.2 | — |
| Desktop page | 310.7 | — |
| E Ink page | 220.5 | 215.9 |
| E Ink Light | 218.9 | 220.5 |
| E Ink Text only | 206.7 | 204.8 |
| Lazy restored session | 53.2 | — |

All three runtime jobs passed. They assert JS/Wasm, mobile UA, cookie and localStorage persistence, lazy session reload, and blocked font/image requests. They do not measure physical reader performance, peak during initial load, energy, arbitrary sites or touch gestures. [Run 12](https://github.com/BlackF1re/kaarne-web/actions/runs/47922503553). Do not extrapolate amd64 PSS to the reader; memory measured on the 256 MiB armhf target is a release gate.

## Remaining qualification and engine work

The engine is loaded with dlopen only for a live web view or an explicit engine operation. Native start and lazy restored sessions are tested for absence of mapped WebKit/JSC libraries. An idle WebKit context can be released; the loaded engine library remains resident. Session history serialization is bounded to 2 MiB total (256 KiB per tab); metadata may be restored without engine state when over budget. Private tabs omit normal history/session writes; explicit file saves/bookmarks still persist. Automatic unloading is opt-in, does not promise DOM/form/media state, and uses available system memory with LRU eligibility; PSI and swap are diagnostic, not process-specific limits.

Known-domain filtering is a small built-in list, not a maintained full ad-block database. Site options are per exact scheme/host/port and applied before explicit navigations and on load events; not a security policy for redirects. Service workers and Speculation Rules prefetch have per-tab switches for matching features exposed by the installed WebKit build. These are feature settings, not universal network or service-worker isolation controls. A reliable animated-image pause, general resource prefetch suppression and engine frame-rate throttling are not implemented; DNS prefetch setting was removed because it is a no-op in current WebKit. Do not monkey-patch requestAnimationFrame or suspend the entire process to fake tab freezing. Pinch zoom is handled by the engine, with magnification state where available. GTK 3 software rendering and WebRTC capability depend on WebKit version/build. Saved logins are experimental explicit system Secret Service operations, verified HTTPS and same-origin unambiguous forms only; no plaintext fallback, no automatic password capture or submission, no use in private tabs. A keyring service and separate security/UX testing are required. Downloads list is session-local, not a persistent/resumable manager. The text reader is bounded DOM text extraction, not full article reconstruction. No custom WebKit build or physical E Ink qualification has been completed.

## Compact memory profile

Default live views: one at <=320 MiB RAM, two at <=512 MiB, eight otherwise. Compact sets reclamation reference values of 96 MB for each web process and 32 MB for network processes, polling every two seconds. These are not caps on PSS or total browser RAM. Aggressive reclamation may trade latency for memory. Automatic unloading remains opt-in. A/B overrides: KAARNE_WEB_MEMORY_PROFILE=normal or compact; KAARNE_WEB_WEB_MEMORY_MB and KAARNE_WEB_NETWORK_MEMORY_MB override the compact reference values. No sandbox or JIT changes.

## GTK-only optimization
Unloaded tab history now retains bounded serialized bytes rather than opaque engine objects: 256 KiB per tab and 2 MiB across unloaded tabs. URI fallback preserves navigation if a history blob exceeds the budget. Cortex-A8 builds on a single online CPU select the existing single-worker render profile by default; `KAARNE_WEB_RENDER_PROFILE=default` restores engine defaults. `KAARNE_WEB_CACHE_PROFILE=document` tests a moderate HTTP cache while keeping compact page-cache policy. Results and caveats: [GTK low-RAM](gtk-lowram.md).
