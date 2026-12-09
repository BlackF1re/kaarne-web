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
# The custom engine lab is never a product launch. Compare it with stock
# under the same guest conditions, each sample in a fresh service cgroup.
if [ -s /etc/kw-engine-lab ]; then
    prefix=$(cat /etc/kw-engine-lab)
    case "$prefix" in /opt/kaarne-web-engine/*) ;; *) exit 1;; esac
    test -d "$prefix/lib"
    env LD_LIBRARY_PATH="$prefix/lib" ldd /usr/local/bin/kw-probe
    env LD_LIBRARY_PATH="$prefix/lib" ldd /usr/local/bin/kw-probe | grep -F "$prefix/lib/libwebkit2gtk"
    failed=0
    for engine in stock custom; do
        if [ "$engine" = custom ]; then library="$prefix/lib"; else library=""; fi
        reader=0
        case "$engine:$prefix" in custom:*-reader-*) reader=1;; esac
        for budget in 160 144; do
            for fixture in large-webp large-jpeg large-png js core-apis; do
                for repeat in 1 2; do
                    unit="kw-$engine-$budget-$fixture-$repeat"
                    printf '\nKW_LAB_SAMPLE=%s\n' "$unit"
                    if systemd-run --quiet --wait --pipe --collect --unit="$unit" \
                        --property=User=tester --property=MemoryAccounting=yes \
                        --property=MemoryMax="${budget}M" --property=MemorySwapMax=0 \
                        --property=TimeoutStartSec=180s \
                        --setenv=XDG_RUNTIME_DIR=/run/kw-runtime \
                        --setenv=LD_LIBRARY_PATH="$library" \
                        --setenv=KAARNE_EXPECT_READER="$reader" \
                        dbus-run-session -- xvfb-run -a -s '-screen 0 758x944x16' \
                        python3 -B /src/tests/gtk_extended.py /usr/local/bin/kw-probe \
                        --variant heap-min-no-gl --fixture "/$fixture" --repeat 1 --repeat-index "$repeat" --js-only; then
                        printf 'KW_LAB_SAMPLE_PASS=%s\n' "$unit"
                    else
                        printf 'KW_LAB_SAMPLE_FAIL=%s\n' "$unit"
                        # Stock failures are a measurement control. Custom
                        # failures block the experimental decoder gate.
                        if [ "$engine" = custom ]; then failed=1; fi
                    fi
                done
            done
        done
    done
    # Validate GTK shell's dynamic API resolution and real page rendering
    # with the selected feature-pruned library, not only the C probe.
    if ! runuser -u tester -- env XDG_RUNTIME_DIR=/run/kw-runtime \
        LD_LIBRARY_PATH="$prefix/lib" KAARNE_WEB_JSC_PROFILE=compact \
        KAARNE_EXPECT_READER="$reader" \
        KAARNE_WEB_MEMORY_PROFILE=compact \
        dbus-run-session -- xvfb-run -a -s '-screen 0 758x1024x16' \
        python3 -B /src/tests/smoke.py /usr/bin/kaarne-web arm-js; then
        failed=1
    fi
    exit "$failed"
fi
# Keep sandbox enabled, with no public network (the VM has no NIC).
runuser -u tester -- env XDG_RUNTIME_DIR=/run/kw-runtime KAARNE_WEB_JSC_PROFILE=compact \
    dbus-run-session -- xvfb-run -a -s '-screen 0 758x1024x16' \
    python3 -B /src/tests/smoke.py /usr/bin/kaarne-web arm-vm
