#!/usr/bin/env python3
"""Sample PSS of a Linux browser process tree; do not sum shared RSS as RAM."""
import argparse
import json
from pathlib import Path
import time
import re

def children(root):
    by_parent = {}
    for path in Path('/proc').iterdir():
        if not path.name.isdigit():
            continue
        try:
            raw = (path/'stat').read_text()
            parent = int(raw.rsplit(')',1)[1].split()[1])
            by_parent.setdefault(parent, []).append(int(path.name))
        except (OSError, ValueError, IndexError):
            continue
    found = {root}
    todo = [root]
    while todo:
        for pid in by_parent.get(todo.pop(), ()):
            if pid not in found:
                found.add(pid)
                todo.append(pid)
    return sorted(found)

def snapshot(root):
    totals = dict(Pss=0, SwapPss=0, Rss=0, Private_Dirty=0)
    processes = []
    unreadable = []
    for pid in children(root):
        path = Path('/proc')/str(pid)
        try:
            name = (path/'comm').read_text().strip()
            data = {}
            fields=(path/'stat').read_text().rsplit(')',1)[1].split()
            cpu_ticks=int(fields[11])+int(fields[12])
            threads=int(fields[17])
            # Old kernels may expose smaps but not smaps_rollup.
            try:
                raw = (path/'smaps_rollup').read_text()
            except FileNotFoundError:
                raw = (path/'smaps').read_text()
            for line in raw.splitlines():
                key, _, value = line.partition(':')
                if key in totals:
                    data[key] = data.get(key, 0) + int(value.split()[0])
            if 'Pss' not in data:
                raise OSError('missing Pss')
            for key in totals:
                totals[key] += data.get(key, 0)
            processes.append({'pid': pid, 'name': name, 'cpu_ticks': cpu_ticks, 'threads': threads, **data})
        except (OSError, ValueError, IndexError):
            unreadable.append(pid)
    mem = {}
    for line in Path('/proc/meminfo').read_text().splitlines():
        key, _, value = line.partition(':')
        if key in ('MemTotal','MemAvailable','SwapTotal','SwapFree'):
            mem[key] = int(value.split()[0])
    return {'unit': 'KiB', 'totals': totals, 'processes': processes,
            'unreadable_or_exited': unreadable, 'system': mem}

def mapping_breakdown(root):
    """PSS by mapping backing, not allocation ownership (anonymous heaps are shared across subsystems)."""
    result=[]
    for pid in children(root):
        p=Path('/proc')/str(pid)
        try:
            groups={}
            group='anonymous'
            for line in (p/'smaps').read_text().splitlines():
                if re.match(r'^[0-9a-f]+-[0-9a-f]+ ',line):
                    fields=line.split(maxsplit=5)
                    name=fields[5] if len(fields)>5 else ''
                    low=name.lower()
                    if not name or name.startswith('[anon') or name=='[heap]': group='anonymous'
                    elif name.startswith('[stack'): group='stack'
                    elif 'memfd:' in low or '/dev/shm' in low or '/sysv' in low: group='shared-buffer'
                    elif any(k in low for k in ('/dri/','libegl','libglx','libglapi','libgallium','libvulkan','libllvm')): group='graphics-library'
                    elif any(k in low for k in ('libwebkit','libwpewebkit','libjavascriptcore')): group='webkit-library'
                    elif any(k in low for k in ('libgst','gstreamer')): group='media-library'
                    elif name.startswith('/'): group='other-file'
                    else: group='other-special'
                elif line.startswith('Pss:'):
                    groups[group]=groups.get(group,0)+int(line.split()[1])
            result.append({'pid':pid,'name':(p/'comm').read_text().strip(),'pss_kib':groups})
        except (OSError,ValueError,IndexError):
            result.append({'pid':pid,'incomplete':True})
    return result

def sample(pid, label, seconds):
    observations = []
    for i in range(max(1, seconds)):
        if not (Path('/proc')/str(pid)).exists():
            raise RuntimeError('browser exited during sampling')
        observations.append(snapshot(pid))
        if i+1 < seconds:
            time.sleep(1)
    report = {'label': label, 'last': observations[-1],
              'peak_sampled_pss_kib': max(x['totals']['Pss'] for x in observations),
              'samples': len(observations),
              'complete': not any(x['unreadable_or_exited'] for x in observations)}
    print(json.dumps(report, ensure_ascii=False), flush=True)
    return report

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pid', type=int)
    parser.add_argument('--seconds', type=int, default=10)
    parser.add_argument('--label', default='browser')
    args = parser.parse_args()
    if args.seconds < 1:
        parser.error('--seconds must be positive')
    sample(args.pid, args.label, args.seconds)
