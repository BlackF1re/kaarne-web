# Kaarne Web 0.1.0 — first public preview

Native GTK3 / WebKitGTK browser with touch-friendly E Ink interface, lazy engine loading, tabs, bookmarks, history, downloads, per-site content controls, private tabs and text-reader mode. Standard Adwaita symbolic icons.

## Packages

| Distribution | Architectures |
| --- | --- |
| Debian 13 (trixie) | amd64, arm64, armhf |
| Ubuntu 24.04 LTS (updated noble) | amd64, arm64, armhf |
| PocketBook PB626 / pb626-linux (Debian 13) | armhf, Cortex-A8/NEON/Thumb-2 tuned |

Choose the asset for your distribution and architecture. The PocketBook package version has the +pb1 suffix. All packages use the distribution's WebKitGTK 4.1 (>= 2.52) with sandboxing; they do **not** contain the experimental custom WebKit. Run as a regular desktop user, not root.

Install a downloaded package with `sudo apt install ./<downloaded-package>.deb`. Use updated repositories (including noble-updates/security on Ubuntu). SHA256SUMS, per-target BUILDINFO and portable source archive are included. Other Linux distributions may compile from source with GTK3 and WebKitGTK 4.1 development packages; RPM/Arch packages are not yet provided.

## Limitations

This is a prerelease, not a hardware-qualified browser. ARMhf WebAssembly is not currently qualified (2.54 dropped ARMv7 JIT/Wasm); ordinary JavaScript has passed the ARM capability test. Very large WebP and other workloads can exceed low RAM budgets. The PocketBook profile disables audio/video, but system WebKit can retain residual media APIs/dependencies. The no-GStreamer engine and decoder changes remain experimental. Keep the distribution WebKit security updates enabled. Real PB626 touch, screen refresh, suspend/resume and memory acceptance still require hardware validation.

The WPE experiment was discontinued; its history is retained in Git and PR #2, not shipped.
