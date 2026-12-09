# Kaarne Web

Native Linux browser based on GTK 3 and WebKitGTK 4.1 (2.52 or newer), with a compact touch interface and optional E Ink mode.

## Features

- HTML, CSS, JavaScript and WebAssembly where supported by the system engine; persistent website data and private tabs. ARMhf Wasm is not qualified.
- Tabs, bookmarks, history, downloads, find, zoom, configurable home page and search engine.
- Lazy engine loading, session restoration, bounded live tabs, optional memory-pressure unloading and pinned tabs.
- Mobile website preference, per-tab and saved site content settings, built-in resource filters and text reader.
- Optional system-keyring login storage and explicit same-origin form filling.
- E Ink mode, software rendering and reduced-motion controls.

## Install

Download the package matching your distribution and CPU from [Releases](https://github.com/BlackF1re/kaarne-web/releases). Debian 13 and Ubuntu 24.04 LTS use separate amd64, arm64 and armhf builds. For PB626 / pb626-linux, choose the Debian 13 Cortex-A8 package (+pb1). Verify SHA256SUMS and install with `sudo apt install ./<package>.deb`. Packages use the distribution's WebKitGTK 4.1 >= 2.52; keep security updates enabled. Other distributions can build from source.

## Build

On Debian 13:
```sh
sudo apt install build-essential pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev libsecret-1-dev adwaita-icon-theme librsvg2-common
make
make test
sudo make install
```

For Cortex-A8 systems running Debian armhf:
```sh
sudo apt install dpkg-dev
sh packaging/build-deb.sh dist cortex-a8
sudo apt install ./dist/kaarne-web_0.1.0+pb1_armhf.deb
```

The generic build is device-independent. The Cortex-A8 profile uses Thumb-2, NEON, hard-float, size optimization and LTO. WebKitGTK is supplied and updated by the distribution. Debian packages are available from [CI](https://github.com/BlackF1re/kaarne-web/actions).

## Usage

Run `kaarne-web [URL]` as a regular desktop user. Menu contains website options, display, memory, session and privacy settings. The mobile preference is a User-Agent hint. Set `KAARNE_WEB_LIVE_TABS` to override the live-view limit (1–128). Automatic unloading is opt-in and can lose live page state.

## CI and releases

Normal package builds use distro WebKit; ARM64 runs natively and dependency images are cached with weekly security refresh. The expensive custom Cortex-A8 WebKit build, ARM system VM, and existing engine artifact recheck are explicit Actions workflows, independent of release packaging. Use the artifact recheck rather than recompiling unchanged WebKit. Bump VERSION for the next public preview.

## Engine development

The GTK3/WebKitGTK engine is the sole production candidate. See [low-RAM optimization](docs/gtk-lowram.md) and [Cortex-A8 engine](docs/cortex-a8-engine.md). Device qualification remains required.

## Status

First public preview (0.1.0); hardware qualification incomplete. See [release notes](docs/release-notes.md) and [testing](docs/testing.md) for measured memory, limitations and device acceptance.

GPL-2.0-or-later.
