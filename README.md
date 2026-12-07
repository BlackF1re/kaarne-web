# Kaarne Web

Lightweight native Linux browser based on GTK 3 and WebKitGTK 4.1. Designed for low-memory systems and E Ink displays without depending on a specific device, desktop or display driver.

## Features

- Modern web rendering, JavaScript, WebAssembly, HTTPS, persistent cookies and site storage.
- Tabs, history, bookmarks, downloads, page search and zoom.
- Lazy native start tabs, confirmation-based background tab unloading and navigation-state restoration.
- Mobile website preference, configurable home URL and per-tab/default content controls.
- Compact top toolbar, on-demand tab list and E Ink mode with software rendering and immediate scrolling.
- Configurable live tab limit; two on systems with up to 512 MiB RAM by default.

## Build

Requires a C compiler, Make, pkg-config, GTK 3 and WebKitGTK 4.1 development packages.

On Debian 13:
```sh
sudo apt install build-essential pkg-config libgtk-3-dev libwebkit2gtk-4.1-dev
make
make test
sudo make install
```

Debian packages are built by [CI](https://github.com/BlackF1re/kaarne-web/actions). Download the artifact for your architecture, extract it and install the package with APT. The engine is supplied and updated by the distribution.

For PocketBook 626 Plus and other Cortex-A8 systems running Debian armhf:
```sh
sudo apt install dpkg-dev
sh packaging/build-deb.sh dist cortex-a8
sudo apt install ./dist/kaarne-web_0.1.0+pb1_armhf.deb
```

The Cortex-A8 profile enables Thumb-2, NEON, hard-float, size optimization, LTO and E Ink mode by default. The generic profile has no device-specific flags. Both use the distribution's WebKitGTK engine.

## Usage

Run `kaarne-web [URL]` as a regular desktop user. Use Menu to toggle E Ink mode, reduce page animations or unload background tabs. Set `KAARNE_WEB_LIVE_TABS` to override the live tab limit (1–32). Unloading loses unsaved page state.

## Status

Early development. Device performance, display compatibility and memory limits require hardware testing. See [testing](docs/testing.md).

GPL-2.0-or-later.
