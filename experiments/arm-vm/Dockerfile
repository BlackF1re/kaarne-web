# Full system ARMhf guest; Docker/QEMU user-mode is only the build environment.
FROM arm32v7/debian:trixie
ENV DEBIAN_FRONTEND=noninteractive
RUN printf '#!/bin/sh\nexit 101\n' >/usr/sbin/policy-rc.d && chmod 755 /usr/sbin/policy-rc.d \
    && apt-get update \
    && apt-get install -y --no-install-recommends systemd-sysv initramfs-tools linux-image-armmp kmod \
       build-essential pkg-config dpkg-dev libgtk-3-dev libwebkit2gtk-4.1-dev libsecret-1-dev \
       xvfb xauth xdotool dbus-daemon bubblewrap python3 fonts-dejavu-core libgl1-mesa-dri \
       iproute2 procps ca-certificates at-spi2-core libwebp-dev python3-pil zstd \
    && kernel=$(ls /lib/modules | head -n1) \
    && test -s "/boot/vmlinuz-$kernel" \
    && printf 'virtio_mmio\nvirtio_blk\next4\n' >> /etc/initramfs-tools/modules \
    && printf 'MODULES=most\n' > /etc/initramfs-tools/conf.d/kw-virtio \
    && update-initramfs -u -k "$kernel" \
    && test -s "/boot/initrd.img-$kernel" \
    && lsinitramfs "/boot/initrd.img-$kernel" > /tmp/kw-initrd-files \
    && for pair in 'VIRTIO_MMIO:virtio_mmio' 'VIRTIO_BLK:virtio_blk' 'EXT4_FS:ext4'; do \
         config=${pair%:*}; module=${pair#*:}; \
         grep -qx "CONFIG_$config=y" "/boot/config-$kernel" || \
           grep -Eq "/$module\\.ko(\\.(xz|zst|gz))?$" /tmp/kw-initrd-files || exit 1; \
       done
COPY . /src
RUN sh /src/packaging/build-deb.sh /tmp/kw-deb cortex-a8 \
    && apt-get install -y --no-install-recommends /tmp/kw-deb/*.deb \
    && cc -O2 -Wall -Wextra -Werror /src/tests/webp_direct.c -o /usr/local/bin/kw-webp-direct $(pkg-config --cflags --libs libwebp libwebpdemux) \
    && cc -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Os /src/tests/gtk_extended_probe.c -o /usr/local/bin/kw-probe $(pkg-config --cflags --libs gtk+-3.0 webkit2gtk-4.1) \
    && python3 /src/tests/generate_images.py /opt/kaarne-images \
    && useradd -m tester \
    && install -m755 /src/experiments/arm-vm/test.sh /usr/local/sbin/kw-vm-test \
    && install -m644 /src/experiments/arm-vm/test.service /etc/systemd/system/kw-vm-test.service \
    && mkdir -p /etc/systemd/system/multi-user.target.wants \
    && ln -s ../kw-vm-test.service /etc/systemd/system/multi-user.target.wants/kw-vm-test.service \
    && printf '/dev/vda / ext4 defaults 0 1\n' >/etc/fstab \
    && rm -f /usr/sbin/policy-rc.d \
    && truncate -s 0 /etc/machine-id \
    && apt-get clean && rm -rf /var/lib/apt/lists/*
