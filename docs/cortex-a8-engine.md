# Cortex-A8 WebKitGTK engine

The first custom engine attempt uses upstream 2.54.4 (2026-12-02), GTK3/X11 and a Debian 13 armhf dependency sysroot. The compiler runs natively on amd64, not under QEMU; only the target package setup and CPU-model smoke check use emulation. It does not modify Debian packages or install anything into the reader.

## Feature policy

Keep JavaScript/JIT, WebAssembly, HTML/CSS, Canvas, WebGL, audio/video, PDF.js, AVIF/JPEG XL, web fonts, cookies, storage, authentication, sandbox and TLS. Preserve the default media and accessibility capabilities. Omit GTK4, Wayland (this target-specific build only), MiniBrowser, WebDriver, docs, introspection, gamepad, speech synthesis, sysprof tracing and backtrace library. These omissions do not guarantee substantial RAM savings; separate tools normally cost no runtime memory. Gamepad and speech synthesis web APIs are intentionally omitted. WebRTC is off by upstream default. No arbitrary code execution or JS isolation changes.

Cortex-A8: clang 19, ARMv7-A Thumb-2, NEON, hard float, -O2 and no debug info. The WebKit 2.54.4 source requires Thumb-2 detection for ARM/Linux JIT; mimalloc is already the ARM32 default. Verify those CMake features and ELF attributes. No fast-math, forced LTO, architecture beyond ARMv7-A or JIT tier removal. Compare -Os later (manual workflow input) using the same fixtures. The first profile preserves GPU/GBM build support and software fallback; do not cut WebGL or force a graphics backend without runtime tests.

## Build

From repository root on an amd64 Linux builder with Docker and ARM binfmt:
```sh
docker build -f experiments/cortex-a8/Dockerfile -t kw-cortex-a8 .
mkdir -p out
docker run --rm -e JOBS=2 -v "$PWD/out:/out" kw-cortex-a8 o2 configure
docker run --rm -e JOBS=2 -v "$PWD/out:/out" kw-cortex-a8 o2 build
```
GitHub Actions runs the full attempt. Configuration, toolchain, ARM ELF metadata and build logs are artifacts. The sysroot uses current trixie packages; the package list is recorded. Only the upstream tarball is version/checksum pinned. The release may require build fixes for Debian's toolchain; an attempted build is not a completed engine. No upstream patches from Debian are applied. Test the resulting engine with QEMU Cortex-A8 JSC smoke, then native browser fixtures (PSS, system RAM, latency, media and physical touch). QEMU results are not benchmarks.

The archive is staged under /opt/kaarne-web-engine/2.54.4-cortex-a8-o2, with its helpers at their compiled prefix. It is an experimental engine archive, not a supported Debian package. Install matching runtime dependencies before testing; do not replace distro files. After qualified installation, an isolated test can launch the existing browser with LD_LIBRARY_PATH set only for the process and a disposable XDG profile; verify /proc/PID/maps and the WebKit helper executable paths. Do not use for public browsing until security and compatibility acceptance. Keep stock package updates. A production package needs licensing/redistribution review, dependencies, reliable rollback and upstream security update automation.

## Acceptance

Compare stock Debian WebKitGTK on the same ARMhf rootfs and tuned engine at identical viewport, software rendering, content policy and cache state. Run simple, DOM, canvas, combined and modern web API fixtures; then representative websites. Record PSS and peak system memory, OOM, CPU/latency, zram and native touch. Compare complete browser process trees, not library sizes. Target <=125 MiB PSS for simple pages; 256 MiB hardware acceptance remains mandatory.

## Low-RAM process policy

The version-specific source patch skips speculative WebProcess prewarming on GTK devices with <=320 MiB physical RAM. Normal process creation, process swapping, site isolation and sandbox are unchanged. No extra process is reserved merely to accelerate future navigation; cold navigation can take longer. The patch is emitted as an artifact and must be reapplied/reviewed for each engine update. Upstream DocumentViewer cache model already disables back/forward page cache, caps the object cache at 8 MiB on systems below 512 MiB and disables disk HTTP cache. A small disk cache (DocumentBrowser with page cache disabled) is a separate candidate for reducing repeated network and decode costs; benchmark before changing defaults. Neither option imposes a total RAM cap.
