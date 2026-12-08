# WPE migration experiment

## Status

The current Kaarne Web frontend uses WebKitGTK 4.1. WPE is a candidate, not yet the default. Do not install the probes as the browser. Full UI, permissions, dialogs, touch input, IME, downloads, session and keyring behavior have not been ported.

Debian 13 ships WPE 2.48.3 and does not provide security support for it ([tracker](https://security-tracker.debian.org/tracker/source-package/wpewebkit)). Use it only with the trusted loopback test fixture. The intended engine is upstream [WPE 2.54.4](https://wpewebkit.org/release/wpewebkit-2.54.4.html) or a newer security release. Debian sid packages are used only in isolated development CI, not installed into a Debian 13 reader.

## Comparison

The engine probe has three compile targets: GTK 4.1, legacy WPE 2.0 with FDO SHM, and WPE 2.54+ with WPEPlatform headless. Legacy receives SHM buffers and releases them promptly. The fixtures check JS/Wasm, canvas, frame notifications, viewport and DPR. Compact uses 96 MB web and 32 MB network memory reclamation references (not hard caps). GTK explicitly uses software rendering. WPE headless and GTK Xvfb are different output paths: measurements include that difference and cannot establish physical renderer performance.

On a native Debian 13 test host:

```sh
sudo apt install build-essential pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libwpewebkit-2.0-dev libwpebackend-fdo-1.0-dev libwpe-1.0-dev libwayland-dev python3 xvfb xauth dbus-daemon bubblewrap fonts-dejavu-core
make -f experiments/Makefile gtk legacy
dbus-run-session -- xvfb-run -a -s '-screen 0 758x944x24' python3 tests/engine_bench.py build/probe/probe-gtk build/probe/probe-wpe-legacy
```

On a separate system with WPE >=2.54 and WPEPlatform:

```sh
make -f experiments/Makefile gtk wpe
dbus-run-session -- xvfb-run -a -s '-screen 0 758x944x24' python3 tests/engine_bench.py build/probe/probe-gtk build/probe/probe-wpe
```

Use native ARMhf execution for RAM; QEMU only builds/checks ABI. Repeat at least three times, account for display server/compositor, other processes, zram and system baseline. Record old firmware PSS with tests/memory.py when /proc/PID/smaps_rollup exists, otherwise sum Pss from /proc/PID/smaps if permitted. Measure identical local pages and cold/warm launches. Capture peak sampled PSS, steady PSS, MemAvailable, CPU and physical tap-to-visible latency. A fixture is not a compatibility suite. Target <=125 MiB total browser PSS on a simple page with system headroom, no OOM and security mechanisms active.

## Target display integration

The reader uses Xorg plus an EPD bridge. WPEPlatform does not provide a GTK3 widget. The planned adapter owns a WPEView and a GTK drawing surface (or separately qualified direct output path). It must implement buffer ownership/release, input, clipboard, dialogs, accessibility, GTK IME, select menus, pointer/touch dispatch and pinch zoom. Preserve shell and site policy. WPE and GTK libraries have overlapping GType/API names: build separate executables or engine processes, never load both into one process. Do not bypass the existing EPD bridge or take over DRM in an active Xorg session.

Prefer SHM, one retained presentation buffer, damage/region coalescing, no screenshot thumbnails, prompt release of producer buffers. A 758x944 ARGB32 frame is 2.73 MiB; RGB565 is 1.36 MiB. Negotiate format, stride, alpha and ownership. Decouple EPD refresh cadence from browser event semantics; do not modify page requestAnimationFrame or stall the renderer indefinitely. 16-bit output and native touch require qualification.

## Engine build

Build in a dedicated builder with the target sysroot, not on a 256 MiB reader. Verify the release checksum, record dependencies/configuration, preserve sandbox, JIT, TLS and web APIs. Compare upstream default allocator vs mimalloc if available, default vs size optimization, software vs accelerated compositor and tile/cache tuning one change at a time. Cortex-A8 hard-float NEON flags must be validated against ARM/JIT code generation; do not force Thumb or LTO globally without tests. Do not strip feature support to claim full functionality.

experiments/build-wpe.sh is an untested source-build recipe. It configures/builds a pinned upstream release and never installs it. Install upstream build dependencies first; supply the target toolchain/sysroot as additional CMake arguments. Use packaging and security update automation before production.

## Stock firmware measurement

```sh
sh experiments/memory-snapshot.sh BROWSER_PID 15 1 > stock.tsv
```

This read-only POSIX shell sampler does not require Python, and falls back from smaps_rollup to smaps. For each sample, sum the process PSS column (KiB) only if there are no missing processes. Columns: process, PID, comm, PSS, RSS, Private_Dirty, SwapPss (NA if unavailable), user CPU ticks, system CPU ticks. System RAM, PSI and zram counters are separate. Old kernels may not expose MemAvailable, SwapPss or PSI. Do not equate MemFree with available memory. Verify helper processes are descendants; separately capture any reparented or shared renderer, without double counting. Use the same trusted local HTTP pages, viewport and idle intervals for Chromium and WPE. Never sign in to an obsolete browser for this experiment.

## Experimental X11 adapter

The optional wpe-x11 target builds a small single-view WPEPlatform display/toplevel/view implementation with GTK3 and a software SHM-only presentation surface. It copies each frame into one retained Cairo buffer, acknowledges and releases producer buffers asynchronously, and forwards basic mouse, wheel and keyboard events. It deliberately rejects unsupported DMA-BUF frames rather than guessing formats. This is a proof of concept, not the full browser frontend. No native touch/IME, popup integration, accessibility or physical EPD timing has been qualified. Build with make -f experiments/Makefile wpe-x11 against WPE >=2.54. The same fixture can exercise probe-wpe-x11, so its PSS can be compared against headless WPE and GTK, including presentation overhead.


## Measured baseline (Engine comparison #6)

Debian sid, 2.54.4, amd64, 758×944, sandbox enabled. Final PSS MiB; one run per configuration. GTK normal 256.3 / 276.7 (simple / heavy), GTK compact 246.2 / 269.0, WPE headless normal 293.7 / 452.8, compact 282.0 / 434.9, WPE X11 normal 299.9 / 465.6, compact 282.9 / 442.1. [Run](https://github.com/BlackF1re/kaarne-web/actions/runs/47929356190). Legacy WPE on trixie aborted; no valid WPE legacy measurement. Do not promote WPE based on branding alone. The load phase previously sampled every 500 ms and missed fast startup peaks; reported steady PSS remains valid but startup peak data is not reliable.

## Rendering tuning experiment

The new matrix compares compact GTK and WPE X11 with baseline, one Skia CPU painting worker, Mesa llvmpipe worker limit, software Canvas feature (explicitly checked through WebKitFeature API), raster + Mesa, and all combined. Same CPU rendering environment, two fresh processes per case; simple, DOM-only, Canvas-only and combined fixtures. No JavaScript, Canvas, Wasm or security feature is disabled. Software Canvas can change speed, not the intended API. If the installed engine doesn't expose the requested feature, the test fails explicitly.

Sampling is now approximately 50 ms during load, includes the ready sample, and reports steady median PSS, thread counts, CPU ticks and mapping categories. Mapping categories identify mapped files/shared buffers and anonymous pages, not heap allocation ownership. Peak remains sampled, not an exact high-water mark. CPU ticks are a proxy, not energy. Repeat runs on the target; no ARM PSS can be inferred from amd64.

`KAARNE_WEB_RENDER_PROFILE=single-worker` opts into single-worker Skia, Mesa and CPU rendering in the actual GTK application before engine load. `KAARNE_WEB_SOFTWARE_CANVAS=1` requests software Canvas if exposed. These are experimental overrides, not defaults or validated production settings. No automatic GPU forcing on general desktop systems. The WPE X11 adapter compares SHM rows and queues one changed band instead of always copying/damaging the full frame; this trades memory reads for fewer copies and redraws. Test latency on the reader.

Upstream 2.54 defaults to mimalloc on 32-bit ARM; avoid treating a redundant allocator change as an optimization. Sources: https://wpewebkit.org/blog/2026-09-16-wpewebkit-2.54.html and https://people.igalia.com/aperez/Documentation/wpe-webkit/environment-variables.html .


## Constrained memory test

The budget workflow compiles a separate Debian sid image without resource limits, then executes each engine with one CPU quota and a hard 192, 256 or 384 MiB cgroup limit, no swap. It records container termination, OOM events and cgroup accounting, separate from PSS. The limits include the test server, Xvfb, page cache and other container processes. They are not a physical-reader RAM model; a failure does not prove native ARMhf incompatibility. Conversely, a pass is not device certification. Tests use only local fixtures with WebKit sandbox enabled. The container settings are CI-only; do not use them to launch a production browser.

`experiments/Dockerfile.budget` is a test image, not a deployable browser package. See [Constrained memory](https://github.com/BlackF1re/kaarne-web/actions/workflows/budget.yml).


## Rendering results (Engine comparison #7)

Compact profile, WebKit 2.54.4, amd64, two runs per configuration (mean of per-run median PSS in MiB). The figures are not native ARM measurements and variants ran on separate CI hosts.

| Engine and variant | Simple | DOM | Canvas | Combined |
| --- | ---: | ---: | ---: | ---: |
| GTK baseline | 267.9 | 263.0 | 264.1 | 279.5 |
| GTK combined | 253.5 | 250.2 | 259.4 | 268.5 |
| WPE X11 baseline | 288.5 | 320.2 | 417.6 | 447.7 |
| WPE X11 software Canvas | 282.4 | 322.4 | 296.6 | 334.6 |
| WPE X11 combined | 285.7 | 322.9 | 300.3 | 336.2 |

[Run 7](https://github.com/BlackF1re/kaarne-web/actions/runs/48016700701). Software Canvas removes roughly 121 MiB on the WPE Canvas fixture and 113 MiB on the combined fixture, retaining JS/Wasm and correct Canvas pixels. Anonymous mapping PSS in the WPE web process on the Canvas fixture fell from approximately 193 MiB to 70 MiB (one run). This is evidence of a graphics-path problem, not an exact native heap attribution. Limiting Mesa workers reduced thread counts but did not show a consistent large PSS saving. GTK still leads in these runs.

Initial no-swap cgroup test with raster+Mesa tuning (before software Canvas): WPE X11 at 256 MiB completed simple and DOM fixtures but recorded two OOM kills on Canvas and combined. At 384 MiB both engines completed all fixtures. Cgroup accounting and PSS are different: library pages can be charged outside the tested cgroup, so a PSS above the limit is possible. [Budget run 1](https://github.com/BlackF1re/kaarne-web/actions/runs/48017074940). The next budget workflow uses the combined variant, including software Canvas.

GTK transport test compares raster+Mesa baseline, forced SHM transport, and GDK OpenGL disabled, on one runner. A distinct feature fixture checks fetch, workers, IndexedDB, localStorage, CSS Grid/Flex, SVG and reports WebGL capability and readback. WebGL unavailability is reported, not silently equated with success. No GL-disabling policy is enabled in the application. Opt-in `KAARNE_WEB_RENDER_PROFILE=single-worker-shm` requests SHM without disabling WebKit's renderer; compare before adopting it.

The legacy probe now explicitly selects the installed libWPEBackend-fdo SONAME; the earlier abort was a missing default backend, not evidence of poor memory performance. Debian stable WPE remains loopback-only. GitHub's standard hosted runner ARM32 execution support is scheduled to end on 2026-12-08 (https://blog.github.com/changelog/2026-11-12-actions-for-arm32-linux-windows-retirement/); native ARMhf acceptance requires another actual ARM32 machine or the reader. QEMU build results are not memory or latency measurements.
