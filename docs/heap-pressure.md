# Heap pressure and lifetime follow-up

Base: a80c7e58ba9513190546bbd64c2f9d7658d8787a (PR #4). No production
web feature has been disabled by this change.

## Shell

Completed downloads retain only a name, progress and outcome instead of
a WebKitDownload reference (which owns a DownloadProxy and request/response
objects). Active transfers and cancellation are unchanged; the downloads
dialog can temporarily own an active object's reference. The history
still contains at most 64 rows unless more than 64 transfers are active.
Avoid redundant security-icon, status and motion updates; changing E Ink
settings no longer reapplies unrelated site settings. These are lifetime
and CPU/paint improvements, not quantified RAM savings.

## Heap experiment

WebKit 2.54 JavaScriptCore Heap.cpp uses small/medium/large heap growth
factors as soft collection targets; the upstream OptionsList.h defaults
are 2, 1.5, 1.24. Compare baseline with 1.5/1.3/default and
1.25/1.2/1.15. Keep JIT, Wasm, generational GC and all normal site APIs
unchanged. More frequent collections can cost latency and CPU; do not
promote any profile from amd64 alone. The probe requires the JSC option
dump to confirm overridden values, and captures stderr. It does not prove
which collection path was taken. Keep no-WebGL as an explicit diagnostic
control, not a default content policy. Previous serial-GC/JIT and media
variants remain available to the Python runner.

The extended CI now uses a fresh container per fixture/repetition, with
144/160 MiB, one CPU, no swap, same 758x944 viewport. Record cgroup peak,
OOM events, process-tree PSS, load latency and steady CPU. Compare the
new baseline to new variants only; old shared-cgroup peaks are not
per-fixture peaks. Cgroup memory includes server, Xvfb and D-Bus; it is
not equal to browser PSS or a physical reader's total memory. Cold
container setup differs from previous runs. Two repetitions are for
screening, not precise estimates. The /media fixture checks API queries,
not real playback. Expand with live allocation retention, navigation,
decoded-image eviction and representative sites before qualification.

## ARMv7 and device acceptance

Upstream removed ARMv7 JIT and Wasm (WebKit commit
857bd4334690edda28e6f535e2f828dbc5064c4d; Igalia 2026-11-30 status).
2.54.4's CMake cache is not proof of runtime support; the current combined
JSC smoke failed. Keep the failed Wasm gate visible. An experimental
2.52.6 build is not safe for public browsing without a security backport
and update policy (WSA-2026-0006/0007). Split JS and Wasm smoke results
before further ARM builds, then compare interpreted JS latency, size,
and memory separately. No weakening of TLS or sandboxing.

The target reader has 256 MiB installed, 223036 KiB MemTotal observed in
stock firmware. Native MemTotal, idle DE consumption and zram must be
measured, not inferred from the host. pb626-linux already owns XDamage,
dirty tiles and physical waveform scheduling. Browser changes should
reduce rendering work upstream, not duplicate the display driver.
GPU/Lima is not qualified. Test image decoding and cache eviction using
original-pixel Canvas, zoom, intrinsic sizes, animated images and
navigation correctness; no unconditional downscaling. No native
performance claim until ARM hardware qualification.
