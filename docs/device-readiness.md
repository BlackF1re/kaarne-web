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
