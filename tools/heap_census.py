#!/usr/bin/env python3
"""Who holds the host's heap: names the places in the "[heap] sites" lines of a build with WD_HEAP_CENSUS=ON.

  python3 tools/heap_census.py LOG ELF [--top 30]     the last report, and what each place gained since the first one in the game
"""
import argparse
import re
import subprocess

ap = argparse.ArgumentParser()
ap.add_argument('log')
ap.add_argument('elf')
ap.add_argument('--top', type=int, default=30)
ap.add_argument('--first', type=int, default=0, help='the report to compare with (0: the first with over 400 MB in use)')
a = ap.parse_args()
reports, head = [], None
for l in open(a.log, errors='replace'):
    if '[heap] sites' in l:
        reports.append((l[12:20], head, {s[0]: (int(s[1]), int(s[2])) for s in (x.split(':') for x in l.split('last)')[1].split())}))
    elif '[heap] ' in l and 'known here' in l:
        head = l.split('[heap] ')[1].strip()
    elif '[heap] free pieces' in l:
        head += '\n    ' + l.split('[heap] ')[1].strip()
if not reports:
    raise SystemExit('no [heap] lines')
use = lambda r: int(re.search(r'malloc says (\d+) KB in use', r[1])[1])
first = a.first or next((i for i, r in enumerate(reports) if use(r) > 400 << 10), 0)
r0, r1 = reports[first], reports[-1]
print(f'{len(reports)} reports; {r0[0]}: {r0[1]}\n{r1[0]}: {r1[1]}')
sites = sorted(set(r0[2]) | set(r1[2]), key=lambda s: -(r1[2].get(s, (0, 0))[0]))
out = subprocess.run(['/opt/devkitpro/devkitA64/bin/aarch64-none-elf-addr2line', '-f', '-C', '-e', a.elf] + ['0x%x' % (int(s, 16) - 4) for s in sites],
                     capture_output=True, text=True).stdout.split('\n')
name = {s: (out[2 * i][:95], out[2 * i + 1].split('/')[-1][:45]) for i, s in enumerate(sites)}
print('    MB   blocks   MB since   place')
for s in sites[:a.top]:
    n, g = r1[2].get(s, (0, 0)), r0[2].get(s, (0, 0))
    print(f'{n[0] / 1024:7.1f} {n[1]:8} {(n[0] - g[0]) / 1024:+9.1f}   {name[s][0]}  {name[s][1]}')
print('grew most:')
for s in sorted(sites, key=lambda s: -(r1[2].get(s, (0, 0))[0] - r0[2].get(s, (0, 0))[0]))[:14]:
    n, g = r1[2].get(s, (0, 0)), r0[2].get(s, (0, 0))
    print(f'{(n[0] - g[0]) / 1024:+9.1f} MB in {n[1] - g[1]:+} blocks   {name[s][0]}  {name[s][1]}')
