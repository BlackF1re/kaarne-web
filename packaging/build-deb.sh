#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu
src=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ "$#" -gt 0 ]; then out=$(realpath -m "$1"); else out="$src/dist"; fi
arch=$(dpkg --print-architecture)
profile=generic
if [ "$#" -ge 2 ]; then profile=$2; fi
case "$profile" in
    generic) version=0.1.0; tune= ;;
    cortex-a8) test "$arch" = armhf; version=0.1.0+pb1; tune='-mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard -mthumb -flto -DKAARNE_DEFAULT_EINK=1' ;;
    *) echo "Unknown profile: $profile" >&2; exit 2 ;;
esac
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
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
cc $tune -std=c11 -Os -g0 -Wall -Wextra -Werror -Wno-deprecated-declarations \
    -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2 \
    $(pkg-config --cflags gtk+-3.0 webkit2gtk-4.1) \
    "$src/src/main.c" -o pkg/usr/bin/kaarne-web \
    -pie -Wl,-z,relro,-z,now $(pkg-config --libs gtk+-3.0 webkit2gtk-4.1)
pkg/usr/bin/kaarne-web --self-test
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
Depends: $deps, ca-certificates, bubblewrap, gstreamer1.0-plugins-base, gstreamer1.0-plugins-good
Suggests: gstreamer1.0-libav
Description: Lightweight native Linux web browser
 Native GTK3 shell using WebKitGTK with optional E Ink mode.
CONTROL
install -m644 "$src/data/kaarne-web.desktop" pkg/usr/share/applications/
install -m644 "$src/data/kaarne-web.svg" pkg/usr/share/icons/hicolor/scalable/apps/
install -m644 "$src/LICENSE" pkg/usr/share/doc/kaarne-web/copyright
install -m644 "$src/README.md" pkg/usr/share/doc/kaarne-web/README
(cd pkg && find usr -type f -print0 | sort -z | xargs -0 md5sum >DEBIAN/md5sums)
dpkg-deb --root-owner-group --build pkg "$out/kaarne-web_${version}_${arch}.deb"
dpkg-deb -f "$out/kaarne-web_${version}_${arch}.deb" Architecture Depends
