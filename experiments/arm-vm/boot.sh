#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Convert an armhf guest image into a bootable ext4 volume and capture serial output.
set -euo pipefail
image="${1:?guest docker image}"
mkdir -p results rootfs
cid=$(docker create --platform linux/arm/v7 "$image")
trap 'docker rm -f "$cid" >/dev/null 2>&1 || :' EXIT
docker export "$cid" | sudo tar --numeric-owner -xf - -C rootfs
docker rm "$cid"
trap - EXIT
kernel=$(find rootfs/boot -name 'vmlinuz-*' -type f -print -quit)
initrd=$(find rootfs/boot -name 'initrd.img-*' -type f -print -quit)
test -s "$kernel" && test -s "$initrd"
sudo cp "$kernel" vmlinuz
sudo cp "$initrd" initrd.img
sudo chmod 644 vmlinuz initrd.img
truncate -s 4G guest.ext4
sudo mkfs.ext4 -q -F -d rootfs guest.ext4
sudo rm -rf rootfs
timeout 55m qemu-system-arm -machine virt -cpu cortex-a15 -m 768 -smp 1 \
    -nographic -no-reboot -nic none -kernel vmlinuz -initrd initrd.img \
    -drive if=none,file=guest.ext4,format=raw,id=guest \
    -device virtio-blk-device,drive=guest \
    -append 'root=/dev/vda rw console=ttyAMA0 systemd.show_status=0 panic=10' \
    2>&1 | tee results/serial.log
# systemd sends service stdout to the serial console with a journal prefix.
# Accept the exact service sentinel, not arbitrary substrings, and fail
# for a missing/duplicate/nonzero sentinel even if QEMU powered off cleanly.
python3 - results/serial.log <<'PY'
import re, sys
lines = open(sys.argv[1], encoding='utf-8', errors='replace').read().splitlines()
pattern = re.compile(r'^(?:\\[\\s*\\d+\\.\\d+\\]\\s+kw-vm-test\\[\\d+\\]:\\s+)?KW_VM_RESULT=(\\d+)\\s*$')
results = [int(m.group(1)) for line in lines if (m := pattern.fullmatch(line))]
print('Guest result sentinels:', results)
raise SystemExit(0 if results == [0] else 1)
PY
