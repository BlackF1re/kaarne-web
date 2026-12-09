#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu
src=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ "$#" -gt 0 ]; then out=$(realpath -m "$1"); else out="$src/dist"; fi
arch=$(dpkg --print-architecture)
profile=generic
if [ "$#" -ge 2 ]; then profile=$2; fi
version=$(cat "$src/VERSION")
case "$version" in *[!0-9.]*|"") echo "Invalid VERSION" >&2; exit 2;; esac
. /etc/os-release
icons=adwaita-icon-theme
if [ "$ID" = ubuntu ]; then icons=adwaita-icon-theme-full; fi
case "$profile" in
    generic) media_deps=', gstreamer1.0-plugins-base, gstreamer1.0-plugins-good'; media_suggest='gstreamer1.0-libav, ' ;;
    cortex-a8) test "$arch" = armhf; version="$version+pb1"; media_deps=''; media_suggest='' ;;
    *) echo "Unknown profile: $profile" >&2; exit 2 ;;
esac
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -a "$src/Makefile" "$src/VERSION" "$src/src" "$src/data" "$work/"
cd "$work"
mkdir -p debian pkg/DEBIAN pkg/usr/bin pkg/usr/share/applications \
    pkg/usr/share/icons/hicolor/scalable/apps pkg/usr/share/doc/kaarne-web
cat >debian/control <<CONTROL
Source: kaarne-web
Section: web
Priority: optional
Maintainer: Kaarne Web contributors

Package: kaarne-web
Architecture: $arch
Description: E Ink WebKit browser
CONTROL
make PROFILE="$profile" test
make PROFILE="$profile" PREFIX=/usr DESTDIR="$work/pkg" install
strip --strip-unneeded pkg/usr/bin/kaarne-web
deps=$(dpkg-shlibdeps -O -e pkg/usr/bin/kaarne-web | sed -n 's/^shlibs:Depends=//p')
test -n "$deps"
cat >pkg/DEBIAN/control <<CONTROL
Package: kaarne-web
Version: $version
Architecture: $arch
Maintainer: Kaarne Web contributors
Section: web
Priority: optional
Depends: $deps, libwebkit2gtk-4.1-0 (>= 2.52), ca-certificates, bubblewrap, $icons, librsvg2-common$media_deps
Suggests: ${media_suggest}gnome-keyring
Description: Lightweight native Linux web browser
 Native GTK3 shell using WebKitGTK with optional E Ink mode.
CONTROL
install -m644 "$src/LICENSE" pkg/usr/share/doc/kaarne-web/copyright
install -m644 "$src/README.md" pkg/usr/share/doc/kaarne-web/README
(cd pkg && find usr -type f -print0 | sort -z | xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --root-owner-group --build pkg "$out/kaarne-web_${version}_${arch}.deb"
dpkg-deb -f "$out/kaarne-web_${version}_${arch}.deb" Architecture Depends
{
    printf 'Architecture: %s\nProfile: %s\nDistribution: %s\nVersion: %s\n' "$arch" "$profile" "$PRETTY_NAME" "$version"
    cc --version | head -n1
    pkg-config --modversion webkit2gtk-4.1
    readelf -h -A pkg/usr/bin/kaarne-web
} >"$out/BUILDINFO"
