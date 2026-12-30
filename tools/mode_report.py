#!/usr/bin/env python3
"""What each graphics preset cost in a console session, docked and handheld apart: the ten-second windows of a log by the mode that was on.

  python3 tools/mode_report.py LOG [LOG ...]     logs of one session in the order they were written (009.2 009.1 009)
"""
import collections
import re
import sys


def pct(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, int(len(v) * p))] if v else float('nan')


mode, dock, changed, rows = 'auto', False, 0.0, collections.defaultdict(list)
memory = []
for path in sys.argv[1:]:
    draws = None
    for l in open(path, encoding='utf-8', errors='replace'):
        m = re.match(r'\[\d{4}-\d\d-\d\d (\d\d):(\d\d):(\d\d)', l)
        if not m:
            continue
        now = int(m[1]) * 3600 + int(m[2]) * 60 + int(m[3])
        if '[wd] render config' in l:
            m = re.search(r'render config (.*?) \(0x\w+\): (\w+)', l)
            if m:
                new = 'the test' if m[1] == 'test' else m[2]
                if new != mode:
                    mode, changed = new, now
        elif 'Switch: now docked' in l:
            dock, changed = True, now
        elif 'Switch: now handheld' in l:
            dock, changed = False, now
        elif 'game frames (' in l:
            m = re.search(r'\[renut\] ([\d.]+) s: (\d+) game frames \(([\d.]+) fps\), render thread busy ([\d.]+) ms a frame \(\d+ frames\), GPU ([\d.]+) ms', l)
            cur = (now, float(m[3]), float(m[4]), float(m[5]), int(m[2])) if m else None
        elif 'fast draws (banjo_renut_fast_draw)' in l:
            m = re.search(r': (\d+) fast, (\d+) full', l)
            draws = int(m[1]) + int(m[2])
        elif 'frame pacing (' in l and cur and draws is not None:
            m = re.search(r'1 % low ([\d.]+) fps.*?the longest ([\d.]+) ms', l)
            w = re.search(r'50th / 90th / 99th / 99.9th percentiles ([\d.]+) / ([\d.]+) / ([\d.]+)', l)
            if m and w and cur[4] and draws / cur[4] > 600 and cur[0] - changed > 13:
                rows[(mode, 'dock' if dock else 'handheld')].append(cur[1:4] + (draws / cur[4], float(m[1]), float(w[2]), float(w[3]), float(m[2])))
            cur = None
        elif 'Memory: heap ' in l and 'never handed out' in l:
            m = re.search(r'heap (\d+) MB taken.*?(\d+) MB never', l)
            memory.append((now, int(m[1]), int(m[2])))
print('mode      where     windows   fps  worst tenth  at 29.3+   render ms (worst)   GPU ms (worst)   draws   1 % low   99th ms   longest ms')
for (m, w), v in sorted(rows.items(), key=lambda x: -len(x[1])):
    c = list(zip(*v))
    print(f'{m:9} {w:8} {len(v):6}  {pct(c[0], .5):6.1f} {pct(c[0], .1):8.1f} {100 * sum(x >= 29.3 for x in c[0]) / len(v):9.0f} % '
          f'{pct(c[1], .5):10.1f} {pct(c[1], .9):7.1f} {pct(c[2], .5):10.1f} {pct(c[2], .9):7.1f} {pct(c[3], .5):9.0f} {pct(c[4], .5):8.1f} {pct(c[6], .5):9.1f} {pct(c[7], .5):10.0f}')
if memory:
    step = max(1, len(memory) // 14)
    print('memory (time: heap taken / never handed out, MB):', ', '.join(f'{t // 3600:02}:{t // 60 % 60:02} {a}/{b}' for t, a, b in memory[::step] + memory[-1:]))
