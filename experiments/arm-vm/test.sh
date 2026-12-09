#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu
finish(){
    rc=$?
    trap - EXIT
    printf '\nKW_VM_RESULT=%s\n' "$rc"
    sync
    systemctl --no-block poweroff
    exit "$rc"
}
trap finish EXIT
uname -a
dpkg --print-architecture
dpkg-query -W libwebkit2gtk-4.1-0
ip link set lo up
/usr/local/bin/kw-webp-direct
install -d -m700 -o tester -g tester /run/kw-runtime
# Prove the guest kernel can create the required sandbox namespace.
runuser -u tester -- bwrap --unshare-user --uid 0 --gid 0 --ro-bind / / /bin/true
# Keep sandbox enabled, with no public network (the VM has no NIC).
runuser -u tester -- env XDG_RUNTIME_DIR=/run/kw-runtime KAARNE_WEB_JSC_PROFILE=compact \
    dbus-run-session -- xvfb-run -a -s '-screen 0 758x1024x16' \
    python3 -B /src/tests/smoke.py /usr/bin/kaarne-web arm-vm
