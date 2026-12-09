#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
version=2.54.4
sha=de57254e61b024d60f2a17455c7bcee50722a118f2b623afa0ad42ad1d2c0b6d
profile="${1:-o2}"
phase="${2:-build}"
case "$profile" in o2|reader-o2) opt=-O2;; os|reader-os) opt=-Os;; *) exit 2;; esac
# Reference and reader use identical compiler/patches; only feature flags differ.
disable=(ENABLE_GAMEPAD ENABLE_SPEECH_SYNTHESIS ENABLE_WEBDRIVER ENABLE_MINIBROWSER)
enable=(ENABLE_JIT ENABLE_WEBASSEMBLY ENABLE_WEBGL ENABLE_BUBBLEWRAP_SANDBOX USE_MIMALLOC ENABLE_TOUCH_EVENTS ENABLE_CONTENT_EXTENSIONS USE_AVIF USE_JPEGXL USE_WOFF2)
if [[ "$profile" == reader-* ]]; then
    disable+=(ENABLE_PDFJS ENABLE_MEDIA_STREAM ENABLE_MEDIA_RECORDER ENABLE_MEDIA_CAPTURE
        ENABLE_WEB_RTC ENABLE_WEBXR ENABLE_WEBXR_HIT_TEST ENABLE_WEBXR_LAYERS ENABLE_WEBGPU
        ENABLE_ENCRYPTED_MEDIA ENABLE_LEGACY_ENCRYPTED_MEDIA ENABLE_THUNDER
        ENABLE_REMOTE_INSPECTOR ENABLE_NOTIFICATIONS ENABLE_SPELLCHECK ENABLE_POINTER_LOCK
        ENABLE_VIDEO ENABLE_WEB_AUDIO ENABLE_WEB_CODECS ENABLE_MEDIA_SOURCE ENABLE_MEDIA_SOURCE_IN_WORKERS
        ENABLE_MEDIA_SESSION ENABLE_MEDIA_CONTROLS_CONTEXT_MENUS ENABLE_MEDIA_TELEMETRY
        USE_GSTREAMER USE_GSTREAMER_GL USE_GSTREAMER_MPEGTS USE_GSTREAMER_WEBRTC USE_LIBRICE)
else
    enable+=(ENABLE_PDFJS ENABLE_VIDEO ENABLE_WEB_AUDIO USE_GSTREAMER)
fi
features=()
for feature in "${disable[@]}"; do features+=("-D$feature=OFF"); done
for feature in "${enable[@]}"; do features+=("-D$feature=ON"); done
case "$phase" in configure|build) ;; *) exit 2;; esac
prefix="/opt/kaarne-web-engine/$version-cortex-a8-$profile"
mkdir -p /work /out /cache
export CCACHE_DIR=/cache/ccache CCACHE_COMPILERCHECK=content CCACHE_MAXSIZE=2G CCACHE_BASEDIR=/work
# Include target dependency manifest in the compiler cache key; system header changes invalidate reuse.
export CCACHE_EXTRAFILES=/opt/sysroot/target-packages.tsv
ccache -z
trap 'ccache -s > /out/ccache-stats.txt || true' EXIT
cd /work
cp /opt/sysroot/target-packages.tsv /out/
{
    clang-19 --version
    arm-linux-gnueabihf-ld --version | head -1
    cmake --version
    nproc
    cat /proc/meminfo
} > /out/toolchain.txt
archive_path="/cache/webkitgtk-$version.tar.xz"
if ! printf '%s  %s\n' "$sha" "$archive_path" | sha256sum -c --status; then
    curl --fail --location --retry 3 --proto '=https' -o "$archive_path.tmp" "https://webkitgtk.org/releases/webkitgtk-$version.tar.xz"
    printf '%s  %s\n' "$sha" "$archive_path.tmp" | sha256sum -c -
    mv "$archive_path.tmp" "$archive_path"
fi
printf '%s  %s\n' "$sha" "$archive_path" | sha256sum -c -
tar -xf "$archive_path"
src="/work/webkitgtk-$version"
python3 /recipe/low-ram.py "$src" | tee /out/low-ram.patch
# Validate target compiler and linker before configuring a multi-million-line project.
printf 'int main(void){return 0;}\n' >/work/abi.c
clang-19 --target=arm-linux-gnueabihf --gcc-toolchain=/usr --sysroot=/opt/sysroot -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard -mthumb -fuse-ld=lld /work/abi.c -o /work/abi
arm-linux-gnueabihf-readelf -h -A /work/abi | tee /out/abi.txt
qemu-arm -cpu cortex-a8 -L /opt/sysroot /work/abi
cmake -S "$src" -B /work/build -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=/recipe/toolchain.cmake \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -DPORT=GTK -DUSE_GTK4=OFF -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_LIBEXECDIR=libexec \
    -DCMAKE_INSTALL_RPATH="$prefix/lib" -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
    -DCMAKE_C_FLAGS_RELEASE="$opt -DNDEBUG -g0" -DCMAKE_CXX_FLAGS_RELEASE="$opt -DNDEBUG -g0" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DENABLE_X11_TARGET=ON -DENABLE_WAYLAND_TARGET=OFF -DENABLE_QUARTZ_TARGET=OFF \
    -DENABLE_DOCUMENTATION=OFF -DENABLE_INTROSPECTION=OFF -DENABLE_MINIBROWSER=OFF \
    -DENABLE_WEBDRIVER=OFF -DENABLE_GAMEPAD=OFF -DENABLE_SPEECH_SYNTHESIS=OFF \
    -DUSE_LIBBACKTRACE=OFF -DUSE_SYSPROF_CAPTURE=OFF \
    -DENABLE_BUBBLEWRAP_SANDBOX=ON -DBWRAP_EXECUTABLE=/usr/bin/bwrap -DDBUS_PROXY_EXECUTABLE=/usr/bin/xdg-dbus-proxy \
    -DUSE_SYSTEM_MALLOC=OFF "${features[@]}" \
    2>&1 | tee /out/configure.log
cp /work/build/CMakeCache.txt /out/
# Fail rather than silently publish a build with missing required functionality.
# Reject unknown, silently ignored or dependency-forced feature settings.
{
    for feature in "${enable[@]}"; do
        grep -Ex "${feature}:BOOL=ON" /work/build/CMakeCache.txt || { echo "Missing feature: $feature" >&2; exit 1; }
    done
    for feature in "${disable[@]}"; do
        grep -Ex "${feature}:BOOL=OFF" /work/build/CMakeCache.txt || { echo "Unexpected feature: $feature" >&2; exit 1; }
    done
} | tee /out/features.txt
grep -Eq '^ARM_THUMB2_DETECTED:INTERNAL=1$' /work/build/CMakeCache.txt
python3 - <<'PY'
import json
data=json.load(open('/work/build/compile_commands.json'))
for needle in ('-mcpu=cortex-a8','-mfpu=neon','-mfloat-abi=hard','-mthumb'):
    assert any(needle in x.get('command','') for x in data), needle
print('Cortex-A8 compile flags present')
PY
if [ "$phase" = configure ]; then exit 0; fi
cmake --build /work/build --parallel "${JOBS:-2}" 2>&1 | tee /out/build.log
DESTDIR=/work/stage cmake --install /work/build --strip 2>&1 | tee /out/install.log
lib="/work/stage$prefix/lib"
webkit=$(find "$lib" -type f -name 'libwebkit2gtk-4.1.so.*' -print -quit)
jsc=$(find "$lib" -type f -name 'libjavascriptcoregtk-4.1.so.*' -print -quit)
test -n "$webkit" && test -n "$jsc"
# The reader must not link directly against any GStreamer library.
if [[ "$profile" == reader-* ]]; then
    if arm-linux-gnueabihf-readelf -d "$webkit" "$jsc" | grep -Ei 'NEEDED.*libgst'; then
        echo "Reader unexpectedly links to GStreamer" >&2; exit 1
    fi
fi
{
    for elf in "$webkit" "$jsc"; do
        arm-linux-gnueabihf-readelf -h -A -d "$elf"
        size=$(stat -c %s "$elf")
        printf 'File bytes: %s %s\n' "$size" "$elf"
    done
} > /out/engine-elf.txt
# Test the actual custom JSC library under a Cortex-A8 CPU model, not performance.
clang-19 --target=arm-linux-gnueabihf --gcc-toolchain=/usr --sysroot=/opt/sysroot \
    -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard -mthumb -fuse-ld=lld \
    -I"/work/stage$prefix/include/webkitgtk-4.1" /recipe/jsc-smoke.c \
    -L"$lib" -Wl,-rpath-link,"$lib" -ljavascriptcoregtk-4.1 -o /work/jsc-smoke
set +e
for capability in js wasm; do
    qemu-arm -cpu cortex-a8 -L /opt/sysroot -E "LD_LIBRARY_PATH=$lib" /work/jsc-smoke "$capability" 2>&1 | tee "/out/jsc-$capability.txt"
    rc=${PIPESTATUS[0]}
    printf '%s\n' "$rc" > "/out/jsc-$capability.exit"
done
set -e
# Diagnostic results are uploaded even on failure. Never publish a
# release candidate with a missing capability.
test "$(cat /out/jsc-js.exit)" = 0
wasm_ok=$(cat /out/jsc-wasm.exit)
# Preserve a clearly named isolated laboratory artifact so independent
# decoder/renderer tests can proceed even when the Wasm release gate fails.
# The job itself remains failed and the normal release archive is absent.
archive="webkitgtk-$version-cortex-a8-$profile"
if [ "$wasm_ok" != 0 ]; then
    archive="LAB-ONLY-no-wasm-$archive"
    printf '%s\n' "Not qualified for public browsing: missing WebAssembly" > /out/LAB-ONLY.txt
fi
# Isolated prefix, never replace Debian libraries. Includes sources/licenses notice below.
install -d "/work/stage$prefix/share/kaarne-engine"
cp /out/target-packages.tsv /out/CMakeCache.txt /out/engine-elf.txt /out/features.txt "/work/stage$prefix/share/kaarne-engine/"
printf 'Upstream source: https://webkitgtk.org/releases/webkitgtk-%s.tar.xz\nSHA256: %s\n' "$version" "$sha" > "/work/stage$prefix/share/kaarne-engine/SOURCE"
du -sb "/work/stage$prefix" > /out/installed-bytes.txt
find "/work/stage$prefix" -type f -printf '%s %P\n' | sort -nr > /out/installed-files.txt
tar --numeric-owner --owner=0 --group=0 -C /work/stage -cf - "opt/kaarne-web-engine/$version-cortex-a8-$profile" | zstd -T2 -5 -o "/out/$archive.tar.zst"
(cd /out && sha256sum *.tar.zst > SHA256SUMS)
test "$wasm_ok" = 0
