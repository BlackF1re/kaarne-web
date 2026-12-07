#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Read-only native sampler for firmware systems without Python.
# Usage: sh memory-snapshot.sh PID [SAMPLES [SECONDS]]
set -eu
pid=$1
samples=${2:-10}
delay=${3:-1}
case "$pid" in ''|*[!0-9]*) exit 2;; esac
case "$samples" in ''|*[!0-9]*) exit 2;; esac
case "$delay" in ''|*[!0-9]*) exit 2;; esac
test "$samples" -gt 0
test "$delay" -gt 0
printf '# units: KiB; CPU times: cumulative clock ticks; time: epoch seconds\n'
printf '# kernel: '; uname -sr
printf '# root PID: %s\n' "$pid"
n=0
while [ "$n" -lt "$samples" ]; do
    test -r "/proc/$pid/stat" || { echo '# root exited'; exit 1; }
    now=$(date +%s)
    # Snapshot process relationships from stat. comm may contain spaces or ")".
    roots=$(
        for f in /proc/[0-9]*/stat; do
            if IFS= read -r line < "$f"; then
                id=${line%% *}
                rest=${line##*) }
                set -- $rest
                printf '%s %s\n' "$id" "$2"
            fi
        done 2>/dev/null |
        awk -v root="$pid" '{parent[$1]=$2} END {
            seen[root]=1
            do {changed=0; for(p in parent)if(!seen[p] && seen[parent[p]]){seen[p]=1;changed=1}} while(changed)
            for(p in seen) if(seen[p]) print p
        }'
    )
    printf 'sample\t%s\n' "$now"
    for id in $roots; do
        file=/proc/$id/smaps_rollup
        if [ ! -r "$file" ]; then file=/proc/$id/smaps; fi
        if [ ! -r "$file" ]; then printf 'missing\t%s\n' "$id"; continue; fi
        if ! IFS= read -r stat < "/proc/$id/stat"; then printf 'missing\t%s\n' "$id"; continue; fi
        comm=$(cat "/proc/$id/comm" 2>/dev/null || echo unknown)
        rest=${stat##*) }
        set -- $rest
        utime=${12:-0}
        stime=${13:-0}
        values=$(awk '
            /^Pss:/ {p+=$2; found=1}
            /^Rss:/ {r+=$2}
            /^Private_Dirty:/ {d+=$2}
            /^SwapPss:/ {s+=$2; swap=1}
            END {if(!found)exit 1;printf "%d\t%d\t%d\t%s",p,r,d,swap?s:"NA"}
        ' "$file" 2>/dev/null) || { printf 'missing\t%s\n' "$id"; continue; }
        printf 'process\t%s\t%s\t%s\t%s\t%s\n' "$id" "$comm" "$values" "$utime" "$stime"
    done
    awk '/^(MemTotal|MemAvailable|MemFree|Buffers|Cached|SwapTotal|SwapFree):/{printf "system\t%s\t%s\n",$1,$2}' /proc/meminfo
    if [ -r /proc/pressure/memory ]; then sed 's/^/psi\t/' /proc/pressure/memory; fi
    for z in /sys/block/zram*; do
        if [ -r "$z/mm_stat" ]; then printf 'zram\t%s\t' "$z"; cat "$z/mm_stat"
        elif [ -r "$z/orig_data_size" ]; then
            printf 'zram-legacy\t%s\t' "$z"; cat "$z/orig_data_size" "$z/compr_data_size" "$z/mem_used_total" 2>/dev/null | tr '\n' ' '; printf '\n'
        fi
    done
    n=$((n+1))
    if [ "$n" -lt "$samples" ]; then sleep "$delay"; fi
done
