# syntax=docker/dockerfile:1
# Target dependency sysroot. Only package installation uses ARM emulation.
FROM --platform=linux/arm/v7 debian:trixie AS sysroot
ARG APT_EPOCH=local
RUN echo "APT refresh epoch: $APT_EPOCH" && apt-get update && apt-get install -y --no-install-recommends \
    libc6-dev libstdc++-14-dev libgtk-3-dev libglib2.0-dev libcairo2-dev \
    libgcrypt20-dev libsoup-3.0-dev libtasn1-6-dev libharfbuzz-dev libicu-dev \
    libjpeg-dev libepoxy-dev libxml2-dev libxslt1-dev libpng-dev libsqlite3-dev \
    zlib1g-dev libwebp-dev libatspi2.0-dev libsecret-1-dev libdrm-dev libgbm-dev \
    libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libgstreamer-plugins-bad1.0-dev \
    libgudev-1.0-dev libx11-dev libxcomposite-dev libxdamage-dev libxrender-dev \
    libxt-dev libxext-dev libxi-dev libxkbcommon-dev libfreetype-dev libwoff-dev \
    libavif-dev libjxl-dev liblcms2-dev libopenjp2-7-dev libseccomp-dev \
    libhyphen-dev libenchant-2-dev libsystemd-dev libegl-dev libgles-dev \
    libwayland-dev wayland-protocols libgraphene-1.0-dev \
    bubblewrap xdg-dbus-proxy \
    && rm -rf /var/lib/apt/lists/*
RUN dpkg-query -W > /target-packages.tsv

FROM --platform=linux/amd64 debian:trixie
ARG APT_EPOCH=local
RUN echo "APT refresh epoch: $APT_EPOCH" && apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates curl xz-utils gettext gcc g++ clang-19 lld-19 llvm-19 gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf \
    binutils-arm-linux-gnueabihf cmake ninja-build pkg-config ccache \
    ruby python3 python3-packaging perl gperf bison flex unifdef \
    libglib2.0-dev-bin libglib2.0-bin wayland-protocols libwayland-bin \
    xdg-dbus-proxy bubblewrap qemu-user file zstd \
    && rm -rf /var/lib/apt/lists/*
COPY --from=sysroot /usr /opt/sysroot/usr
COPY --from=sysroot /target-packages.tsv /opt/sysroot/target-packages.tsv
# Debian 13 is usr-merged; target absolute symlinks must not resolve into host libraries.
RUN ln -s usr/lib /opt/sysroot/lib && ln -s usr/bin /opt/sysroot/bin \
    && python3 -c 'import os; root="/opt/sysroot"; exec("for d, ds, fs in os.walk(root):\n for n in ds+fs:\n  p=os.path.join(d,n)\n  if os.path.islink(p):\n   target=os.readlink(p)\n   if target.startswith(\"/\"):\n    os.unlink(p); os.symlink(os.path.relpath(root+target,d),p)")'
COPY experiments/cortex-a8 /recipe
ENTRYPOINT ["/recipe/build.sh"]
