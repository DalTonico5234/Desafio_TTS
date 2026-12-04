#!/usr/bin/env python3
"""
@file    vcd_check.py
@brief   Checks task timing in the VCD file recorded by Wokwi logic analyzer

@note    Channels (test/diagram_test.json)
         D0 = LED1 (D12)   D1 = LED2 (D13)
         D2 = segment a    D3 = segment e    D4 = segment g
         D5 = serial TX (D1)
@note    Segments a, e and g change in every transition 0->1->...->9->0
@note    A serial message starts at a falling edge (start bit) after > 5 ms idle.
         The first message is skipped: start text and first ADC line are
         sent together
@note    Usage: vcd_check.py file.vcd   (returns 0 if all checks pass)

@author  Leonardo Rezende (2024102899)
@author  Leonardo Roxo (2024101213)
@date    04/12/2026
"""
import sys

UNIT_MS = {'s': 1e3, 'ms': 1.0, 'us': 1e-3, 'ns': 1e-6, 'ps': 1e-9, 'fs': 1e-12}

def read_vcd(path):
    """returns {channel: [(time in ms, value), ...]}"""
    with open(path) as f:
        text = f.read()
    header, _, body = text.partition('$enddefinitions')
    # $timescale <n> <unit> $end  (may be split in several lines/tokens)
    ts = header.split('$timescale', 1)[1].split('$end', 1)[0].split()
    ts = ''.join(ts)
    num = ''.join(c for c in ts if c.isdigit())
    unit = ts[len(num):]
    if unit not in UNIT_MS or num not in ('1', '10', '100'):
        sys.exit(f"unsupported timescale: {ts}")
    scale = int(num) * UNIT_MS[unit]          # ms per VCD time unit

    ids, edges, t = {}, {}, 0
    for line in header.splitlines():
        p = line.split()
        if p and p[0] == '$var':
            ids[p[3]] = p[4]
            edges[p[4]] = []
    for line in body.splitlines():
        line = line.strip()
        if line.startswith('#'):
            t = int(line[1:])
        elif line and line[0] in '01' and line[1:] in ids:
            edges[ids[line[1:]]].append((t * scale, int(line[0])))
    return edges

def changes(ev):
    """keep only real level changes"""
    out, last = [], None
    for t, v in ev:
        if v != last:
            out.append((t, v))
        last = v
    return out[1:]                      # first entry is initial value

def groups(times, gap):
    """first time of each group of events closer than gap ms"""
    out = []
    for t in sorted(times):
        if not out or t - last > gap:
            out.append(t)
        last = t
    return out

def check(name, times, period, tol, skip=0):
    iv = [b - a for a, b in zip(times, times[1:])][skip:]
    bad = [x for x in iv if abs(x - period) > tol]
    lo, hi = (min(iv), max(iv)) if iv else (0, 0)
    print(f"  {name:8s} period {period:4d} ms  intervals {len(iv):3d}  "
          f"min {lo:9.4f}  max {hi:9.4f}  bad {len(bad)}")
    return len(bad) == 0 and len(iv) > 0

if len(sys.argv) < 2:
    sys.exit(f"usage: {sys.argv[0]} file.vcd")
e = read_vcd(sys.argv[1])
missing = [ch for ch in ('D0', 'D1', 'D2', 'D3', 'D4', 'D5') if not e.get(ch)]
if missing:
    print(f"VCD {sys.argv[1]}: channel(s) {', '.join(missing)} missing or empty "
          "(check logic analyzer in test/diagram_test.json)")
    print("FAIL")
    sys.exit(1)
led1 = [t for t, v in changes(e['D0'])]
led2 = [t for t, v in changes(e['D1'])]
disp = groups([t for ch in ('D2', 'D3', 'D4') for t, v in changes(e[ch])], 1.0)
tx = changes(e['D5'])
msgs, lastedge = [], -1e9
for t, v in tx:
    if v == 0 and t - lastedge > 5.0:
        msgs.append(t)
    lastedge = t

print(f"VCD {sys.argv[1]}: {max(t for ch in e.values() for t, v in ch):.1f} ms recorded")
ok = all([
    check('LED1', led1, 300, 0.05),
    check('LED2', led2, 700, 0.05),
    check('DISPLAY', disp, 1000, 0.05),
    check('SERIAL', msgs, 500, 0.05, skip=1),
])
print("PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
