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
