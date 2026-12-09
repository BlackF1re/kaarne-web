# PB626 readiness follow-up

This is a draft, not device qualification. The shell now takes visible
cgroup v2 hard limits and current usage into account on the normal
Debian cgroup mount, in addition to host MemAvailable. Headroom is a
conservative estimate, not a promise of reclaimable memory. Soft limits,
nonstandard cgroup mounts and swap are not used for admission. Do not
treat the limit as a reservation. A user-initiated popup may temporarily
use one additional live view in the one-slot profile if at least 64 MiB
of estimated headroom exists; ordinary limits remain unchanged.
Closing the popup or unloading a background tab frees its slot. Automatic
popups are not accepted. WebProcess termination releases the dead view
on the GTK idle queue and shows an explicit retry page; no automatic
retry loop. Unsaved page state may be lost.

ARM capability tests now distinguish JS and Wasm. The new ARMhf package
runtime job uses QEMU user emulation and a sandbox-enabled loopback
fixture at 16-bit depth, not hardware timings. A QEMU namespace failure
is not proof of an engine failure. A failed Wasm gate is not waived.
The custom engine still cannot be published until both standalone gates
pass. No old insecure WebKit is recommended.

Next: actual PB626 sandbox, X11 keyboard/gesture behavior, cgroup limits
and zram, memory/CPU/temperature, sleep/reconnect and flash writes. Test
large JPEG/WebP/PNG/AVIF with original pixel access and zoom before
changing decode policy. Do not bypass the distro E Ink driver or change
physical waveforms. Keep full HTML/CSS/JS, Canvas and site storage.

Fresh compact E Ink profiles default to WebGL off (38 MiB measured
savings in the WebGL fixture). Explicit stored defaults and per-site
options still work; full mode restores WebGL. Native text reader can
explicitly discard the original live page, except protected or busy
pages. The reader remains text-only, not a full article extractor.
Image subsampling is an opt-in feature probe, not a proven decoder
optimization; do not enable without pixel correctness measurements.

Further software qualification: GTK's BitmapImageDescriptor only selects
subsampling levels under USE(CG); ScalableImageDecoder ignores the level.
A preference toggle is not an implementation for GTK, and was removed.
Large JPEG, WebP and PNG fixtures now check intrinsic dimensions, source
pixels before and after zoom and pressure in independent cgroups. The
custom engine recipe includes optional 5/10 Hz coordinated-compositor
coalescing (KAARNE_WEB_COMPOSITOR_RATE), disabled by default; it delays
pending paint scheduling, not JS or the physical E Ink driver. Actual
frame pacing and visual correctness remain unverified. The JSC experiment
now compares forceRAMSize and minimum heap targets; do not enable them
without results. No claim of a decoder port or restored ARMv7 JIT.

## 360-fixture follow-up

CI 48259381211: at 144 MiB (two suites, two repeats, nine fixtures),
baseline 24/36, forced RAM size 24/36, heap-min 28/36, no-WebGL 28/36,
combined 32/36. At 160 MiB all 180 samples passed. JS peak at 160 MiB
trixie 147.6 -> 134.3 MiB and sid 146.9 -> 133.9 with heap-min; all
four JS failures at 144 MiB eliminated. The combined variant's only
remaining failures were large WebP. forceRAMSize alone does not help;
next compare heap-min-no-gl without forceRAMSize. The browser exposes
KAARNE_WEB_JSC_PROFILE=compact for explicit tests; no hard heap cap.

The custom engine recipe now has a narrow opaque static WebP fast path:
libwebp decodes complete full-canvas frames directly into existing
little-endian ARGB backing pixels (BGRA bytes). This eliminates the
second RGBA output buffer, theoretically 24 MiB at 3072x2048. Alpha,
animation and partial input retain the original path. This is a source
patch, not a verified saving; require build and decoder correctness.
Standalone ARMhf JS passed, Wasm failed. User-mode QEMU bubblewrap
namespace creation failed before rendering; full-system VM is the
appropriate software gate. Do not disable sandbox to make CI green.

ARM system VM workflow builds a real Debian armhf guest with its own
Linux kernel and boot-time test service. QEMU virt/Cortex-A15 is not
Cortex-A8 or the reader; it qualifies ARMhf ABI, X11 RGB565, sandbox
namespaces and UI behavior without claiming hardware timings. The guest
has no NIC and only runs local fixtures. Standalone Wasm remains a
separate failing gate. The compact heap profile is used in this VM.
Older queued CI is cancelled by workflow/ref concurrency to avoid
retesting obsolete commits and starving the current candidate.

Direct WebP BGRA equivalence regression: tests/webp_direct.c compares
lossy/lossless 1x1, 37x19 and 3072x2048 source pixels plus guard bytes.
All six passed locally with libwebp 1.5.0 on amd64; ARM system VM also
runs the test. This proves the API byte ordering, not the integrated
WebKit change. A JS-passing custom build with failed Wasm now emits
only LAB-ONLY-no-wasm-* archive and returns failure. Explicit --js-only
local decoder/JS fixtures can test it independently without weakening
the normal Wasm gate. No lab artifact is a release package.

The custom-engine workflow now automatically imports its isolated archive
into a separate no-NIC ARM guest, even if the standalone Wasm gate failed.
The diagnostic guest checks actual libwebkit resolution and compares stock
and custom engines in fresh 144/160 MiB cgroups with the measured heap-min
and no-WebGL policy. Custom failures fail the decoder VM gate. Stock
failures remain visible as the control. This does not certify the custom
engine for release; the independent Wasm gate stays red.

Session privacy and compact lifecycle: WebKitGTK's serialized session
format includes document state and HTTP bodies. Disk restoration now
stores URL/title/content preferences only (normal and compact profiles),
with old opaque State fields discarded on restore and rewritten. This
is not secure erasure of existing flash blocks. In-memory unloaded tabs
still retain bounded navigation state including WebKit scroll history,
except under acute pressure. Restart no longer preserves opaque history
or scroll position. Form resubmission requires explicit confirmation.
Unload current page is an explicit menu/ Ctrl+Shift+U action; active
media, capture, downloads and pinned tabs remain protected. Unchanged
session files are not rewritten. The new compact UI fixture exercises
unload, restoration, one-slot switching and URL-only persistence.

Installed browser memory budget: a new native Debian amd64 workflow tests
the actual .deb, GTK shell, default compact E Ink settings, software
render profile and local JS/image fixtures at 150/160 MiB, one CPU and
no swap. Compare the stock JSC heap with KAARNE_WEB_JSC_PROFILE=compact.
Each fixture starts in a fresh network-isolated cgroup. Failure or an
OOM event fails the test; the results are not device PSS or ARM timing.
This separates browser integration costs from the standalone WebKit probe.

Long-running engine and ARM VM qualification jobs must finish instead of
being repeatedly cancelled by shell-only commits. Engine builds trigger on
changes to their own recipe and decoder fixture paths on project branches
(or PR opening / reopening / explicit dispatch), rather than on every
change to the stacked pull request. ARM VM keeps testing new UI revisions
but lets an already-running job finish. Results must always be associated
with the source revision tested.

## Reader feature-pruned engine profile

reader-o2 (and reader-os for compiler experiments) uses the same upstream
version, patches and toolchain as the reference build. It disables PDF.js,
media capture/stream/recorder, WebRTC, WebXR, WebGPU, EME/DRM, remote
inspector, notifications, spellchecking and pointer lock. The existing
Gamepad, speech synthesis, WebDriver and MiniBrowser exclusions are shared.
Retain video, WebAudio, WebGL, touch, content filters, AVIF, JPEG XL, WOFF2,
JS, Service Workers and ordinary storage/networking. Private upstream
CMake flags are unsupported upstream; verify exact BOOL cache values and
run independent capability fixtures before adoption. Push API has no
standalone CMake switch in this version and is not claimed removed.
Artifacts report actual ELF/installation size and feature list. Both
reference and reader are built in separate jobs. ARM diagnostic VM checks
core APIs and the absence of selected removed APIs, in addition to decoder
and JS tests. No reduction in resident RAM is claimed until measured.

Stock engine compact E Ink defaults now leave WebRTC and WebAudio off in
addition to WebGL, while preserving ordinary audio/video and per-site
settings. Turning RTC off also disables capture. Notifications are denied
in compact E Ink; speculative link prefetch follows the existing option
without disabling preload. Top-level PDF responses are routed to the
existing download chooser even on stock WebKit, so the reader need not
instantiate PDF.js. Open saved files through the desktop file manager;
no downloaded file is executed or automatically opened. A smoke fixture
checks the PDF chooser/cancellation. Existing saved website preferences
are retained. These default changes do not imply measured RAM savings.

Installed .deb measurements (CI 48268212114, prior revision): all seven
fixtures passed at 160 MiB, six of seven at 150 MiB for each heap policy.
Only large WebP OOMed at 150 MiB. JS peak 144.07 -> 129.44 MiB at 160,
143.76 -> 129.64 MiB at 150. These are amd64 cgroup peaks including the
fixture infrastructure, not hardware figures. Custom VM additionally
starts the actual GTK browser with the selected library to check the
public API ABI after feature pruning. Custom build/VM and runtime changes
remain experimental until their own CI is complete.

## No audio/video on the actual PocketBook

The reader-o2 / reader-os engine now explicitly disables USE_GSTREAMER,
video/audio elements, WebAudio, WebCodecs, Media Source and media session
features in addition to earlier capture/RTC exclusions. Reference builds
retain these features solely for A/B measurement. Audit CMake BOOLs and
reject a reader library with a direct DT_NEEDED libgst dependency.
The cortex-a8 browser package permanently masks media flags (including
legacy sessions, saved site settings, and Full preset) and hides those
controls; the generic compact profile follows the same policy for CI.
Keep normal image decoding including animated images, SVG, Canvas 2D,
and WebGL optional. The cortex-a8 .deb no longer explicitly requests
GStreamer plugins; Debian stock WebKit may still pull GStreamer via its
own dependencies. Do not remove system packages blindly. The custom
no-GStreamer engine is not yet a qualified release package. Smoke tests
load a page with all legacy content flags enabled to verify media is
still unavailable. Compare actual binary/dependency sizes and memory.

Regression triage, CI 48278706528 / f317db7: product /media at 150 MiB
failed without an OOM because its old positive media fixture was no longer
appropriate; large WebP failed with a real OOM. Product suite now replaces
the positive media fixture with a negative capability gate (/no-media),
keeps Canvas 2D, disables MediaSource and MediaCapabilities explicitly,
and reports fixture assertions immediately via the window title. Probe
reference media test is preserved for A/B. All resource-limit failures
still fail their respective jobs; no OOM suppression or budget increase.

CI 48279943417 on 31ca307: all 160 MiB product fixtures except the
negative media gate passed; only residual MediaSource exposure failed.
At 150 MiB large WebP additionally OOMed. The stock browser now sets
media preferences before WebView construction and repeats them after
feature flags, explicitly disabling worker MSE and encrypted media.
The strict capability gate is unchanged pending verification. Earlier
custom engine CI 48268201765 compiled and installed the patched engine,
passed ordinary JS, failed Wasm, and produced a lab-only archive; guest
boot failed before any test (missing /dev/vda). Force virtio_mmio,
virtio_blk and ext4 into initramfs, verify module inclusion or built-in
configuration, and reboot on initramfs panic instead of sitting at a shell.

CI 48293342089 confirms stock WebKit 2.54.3 still exposes MediaSource
in spite of its disabled preference; no other tested media API was
present. Stock runtime gate now tests actual HTML media methods, codecs,
WebAudio, WebRTC, capture and WebCodecs and reports the MSE residual
explicitly in the window title/log. A separate strict gate in the custom
reader VM still requires MediaSource absent; the stock engine cannot
qualify as the no-GStreamer release. A WebKit resource filter additionally
blocks media resource loads when MEDIA is off. No JS API spoofing.
The GTK shell now uses standard Adwaita symbolic action icons at 32 px
with 64 px touch targets. Debian package depends on adwaita-icon-theme.
--check-icons validates all action icon names in Adwaita on CI's X server.
The application branding icon is unchanged. No relaxation of OOM gates.

## CI timing and system VM result, 2026-12-09

Release v0.1.0 published from run 48301745036: Debian amd64 job 52 s,
Ubuntu armhf 3m51s, Debian Cortex-A8 7m22s; all packages and publication
about nine minutes. Custom WebKit reference build 148263054688 took
106m14s and failed Wasm only after compilation; not a release dependency.
Repeated custom-engine and full-system VM jobs are now manual laboratory
workflows. Package dependency images use per-distro/target BuildKit cache
with weekly apt refresh; ARM64 uses native hosted runners. Engine build
uses ccache and verified cached source tarball, adaptive workers (max 4).
Cold/warm timings must be measured; savings are not yet established.

Recheck 48297804563: all 40 stock/custom samples passed; the guest emitted
KW_VM_RESULT=0. Stock VM 48297813317 also emitted KW_VM_RESULT=0.
Both jobs were incorrectly red because systemd prefixed the sentinel.
Serial parser now accepts exactly one zero service sentinel. The patched
engine's 144 MiB WebP peak was 97.9 and 97.4 MiB vs stock 121.2 and
118.7 MiB in this VM; both passed. These two samples are preliminary,
not physical device measurements. Keep the strict Wasm gate independent.
