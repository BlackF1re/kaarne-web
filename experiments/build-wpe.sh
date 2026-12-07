#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Requires upstream dependencies; never run on the 256 MiB reader.
set -eu
version=2.54.4
sha=1c26f099933666c14a87424907a67b0cb08263e8ea7c7065af644817c05051f7
if [ "$#" -lt 1 ]; then echo "Usage: $0 BUILD_ROOT [PREFIX] [CMAKE_ARGS...]" >&2; exit 2; fi
mkdir -p "$1"
root="$(realpath "$1")"
prefix="${2:-/opt/kaarne-wpe}"
archive="$root/wpewebkit-$version.tar.xz"
if [ ! -f "$archive" ]; then
    curl --fail --location --proto '=https' --output "$archive.tmp" "https://wpewebkit.org/releases/wpewebkit-$version.tar.xz"
    mv "$archive.tmp" "$archive"
fi
printf '%s  %s\n' "$sha" "$archive" | sha256sum -c -
if [ ! -d "$root/wpewebkit-$version" ]; then tar -xJf "$archive" -C "$root"; fi
shift
if [ "$#" -gt 0 ]; then shift; fi
cmake -S "$root/wpewebkit-$version" -B "$root/build" -G Ninja \
    -DPORT=WPE -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" "$@"
cmake --build "$root/build" --parallel "${JOBS:-2}"
printf 'Build complete. Review CMakeCache.txt and stage with DESTDIR; no installation performed.\n'
