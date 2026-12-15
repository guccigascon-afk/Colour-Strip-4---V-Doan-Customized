#!/usr/bin/env python3
"""gmk.py — Gear Mod Kit single entry point (version in ../VERSION). Python 3 + numpy (scipy for WAV only).

  gmk.py check [--root DIR] [--decisions FILE]
                                     the "done" gate: kit version, netlist sha vs DECISIONS.md, audit, check_sync,
                                     requirement table of the reports. Paste its last block in the reply. FAIL = not done.
                                     Ledger: --decisions FILE, else the only DECISIONS*.md in DIR (0 or 2+ = FAIL).
                                     Gate `dsp:` entry = header[+sync_map][@BOARD]; no @BOARD = the Gate `board:`.
  gmk.py ac <net> --in N[,M] --out N[,M] [--board B] [--set SW1=HI,P1=0.5] [--close U7:2-3[=25]]
            [--gnd 0V,V+,V-] [--f 10:40000:240] [--csv out.csv]
                                     small-signal FR from the netlist itself (MNA), no hand-written deck, no ngspice.
  gmk.py ear A B [--sum] [--null DB]  B against reference A, verdict per row of the ear table (AGENTS.md):
                                     A,B = FR csv (f,dB[,deg]) or WAV pair (same input, same rate) or --thd WAV pair.
  gmk.py version | selftest

ac model (state it in the report): R/C/L as drawn; POT HI-W-LO split x = R(LO-W)/R (circuit fraction, no taper);
RHEOSTAT x*R; TRIMMER `10k@1k5` at nominal; gang `P3=0.3` sets P3A, P3B...; SWITCH sections take position HI/MID/LO
(MID and unset = open); XFMR a:b ideal, every winding 1 mOhm; dual/single op-amps from OPAMP below as VCVS
A0 1e6, GBW 10 MHz, rails = AC ground. Everything else (diodes, transistors, DG412, heads, regulators) is OPEN and listed:
close a path explicitly with --close REF:pinA-pinB[=ohms]. --in on an op-amp output replaces that output.
"""
import cmath, hashlib, math, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import audit_netlist, check_sync

KIT = os.path.dirname(HERE)
VERSION = open(os.path.join(KIT, 'VERSION')).read().strip()
OPAMP2 = {'OPA2134', 'OPA2604', 'OPA2227', 'OPA1612', 'NE5532', 'TL072', 'TL082', 'LM4562', 'LME49720', 'MC33078',
          'NJM4580', 'RC4558', 'OP275', 'AD712', 'LM358', 'OPA2228', 'NE5532A'}
OPAMP1 = {'OPA134', 'OPA604', 'NE5534', 'NE5534A', 'TL071', 'TL081', 'OP27', 'OPA627', 'AD797', 'LM4562S'}
HALVES2 = (('1', '3', '2'), ('7', '5', '6'))              # (out, +in, -in) per half, standard dual pinout
HALVES1 = (('6', '3', '2'),)
A0, GBW, RW, GMIN = 1e6, 10e6, 1e-3, 1e-12

def sha(path, n=64): return hashlib.sha256(open(path, 'rb').read()).hexdigest()[:n]

# ---------------------------------------------------------------- ac (MNA)
def elaborate(net, board, sets, closes, gnd):
    rows, err = audit_netlist.read(net)
    if err: raise SystemExit('FAIL netlist structure:\n' + '\n'.join(err))
    rows = {r: v for (b, r), v in rows.items() if not board or b in (board, None)}
    used, el, open_, notes = set(), [], [], []
    def pos(ref, default):
        for k in (ref, ref[:-1] if ref[-1].isalpha() and len(ref) > 2 else None):
            if k and k in sets: used.add(k); return sets[k]
        notes.append(f'{ref} default {default}'); return default
    for ref, (typ, val, pins) in sorted(rows.items()):
        P = {p: n for p, n in pins.items() if n != '-'}
        v = check_sync.si(val) if val != '-' else None
        if typ in ('TESTPOINT', 'EDGE', 'HEADER', 'SOCKET'): continue
        if re.fullmatch(r'R(_\w+)?|RHEOSTAT|TRIMMER|POT|C(_\w+)?|L(_\w+)?', typ) and v is None:
            raise SystemExit(f'FAIL {ref}: unreadable value {val}')
        two = list(P.values())[:2]
        if re.fullmatch(r'R(_\w+)?', typ) and len(P) == 2: el.append(('R', ref, *two, v))
        elif re.fullmatch(r'C(_\w+)?', typ) and len(P) == 2: el.append(('C', ref, *two, v))
        elif re.fullmatch(r'L(_\w+)?', typ) and len(P) == 2: el.append(('L', ref, *two, v))
        elif typ in ('RHEOSTAT', 'TRIMMER') and len(P) == 2:
            x = 1.0 if '@' in val else float(pos(ref, 0.5))
            el.append(('R', ref, *two, max(v * x, RW)))
        elif typ in ('POT', 'TRIMMER') and {'HI', 'W', 'LO'} <= set(P):
            tot = check_sync.si(val.split('@')[0])
            x = v / tot if '@' in val else float(pos(ref, 0.5))
            el += [('R', ref + '.LO', P['LO'], P['W'], max(tot * x, RW)), ('R', ref + '.HI', P['W'], P['HI'], max(tot * (1 - x), RW))]
        elif typ == 'SWITCH':
            p = pos(ref, 'MID')
            if p not in ('HI', 'MID', 'LO'): raise SystemExit(f'FAIL {ref}: position {p} is not HI/MID/LO')
            if p != 'MID' and 'C' in P and p in P: el.append(('R', ref, P['C'], P[p], RW))
        elif typ == 'XFMR':
            m = re.fullmatch(r'(\d*\.?\d+):(\d*\.?\d+)', val)
            w = {}
            for p, n in pins.items():
                k, _, end = p.rpartition('_')
                if end in ('TOP', 'BOTTOM'): w.setdefault(k, {})[end] = n
            if not m or any(len(e) != 2 for e in w.values()): raise SystemExit(f'FAIL {ref}: cannot read transformer {val} {pins}')
            el.append(('X', ref, [(e['TOP'], e['BOTTOM'], float(m.group(1) if k.startswith('P') else m.group(2))) for k, e in sorted(w.items())]))
        elif typ in OPAMP2 or val in OPAMP2 or typ in OPAMP1 or val in OPAMP1:
            for i, (o, a, b) in enumerate(HALVES2 if (typ in OPAMP2 or val in OPAMP2) else HALVES1):
                if all(k in pins for k in (o, a, b)): el.append(('A', f'{ref}{"AB"[i]}', pins[o], pins[a], pins[b]))
        else:
            open_.append(f'{ref} {typ}')
    for c in closes:
        m = re.fullmatch(r'(\w+):(\w+)-(\w+)(?:=(\S+))?', c)
        if not m or m.group(1) not in rows: raise SystemExit(f'FAIL --close {c}: use REF:pinA-pinB[=ohms] with a ref of this board')
        pins = rows[m.group(1)][2]
        el.append(('R', c, pins[m.group(2)], pins[m.group(3)], float(m.group(4) or RW)))
        open_ = [o for o in open_ if o.split()[0] != m.group(1)]
    unk = set(sets) - used
    if unk: raise SystemExit(f'FAIL --set names not found: {", ".join(sorted(unk))}')
    return el, open_, notes

def solve(el, src, out, freqs, gnd):
    nodes = {}
    def ix(n):
        if n in gnd or n is None: return -1
        return nodes.setdefault(n, len(nodes))
    drop = {e[1] for e in el if e[0] == 'A' and e[2] == src[0]}
    el = [e for e in el if e[1] not in drop]
    for e in el:
        if e[0] in 'RCL': ix(e[2]); ix(e[3])
        elif e[0] == 'A': [ix(n) for n in e[2:]]
        elif e[0] == 'X': [ix(n) for a, b, _ in e[2] for n in (a, b)]
    for n in (*src, *out):
        if n and n not in gnd and n not in nodes: raise SystemExit(f'FAIL node {n} is not on the modelled circuit')
    ex = []                                               # extra unknowns: source, op-amp outputs, windings
    ex.append(('V', src))
    ex += [('A', e) for e in el if e[0] == 'A']
    for e in el:
        if e[0] == 'X': ex += [('W', (e, k)) for k in range(len(e[2]))]
    import numpy as np
    N = len(nodes); M = N + len(ex); H = []
    for f in freqs:
        s = 2j * math.pi * f
        Y = np.zeros((M, M), complex); rhs = np.zeros(M, complex)
        for k in range(N): Y[k, k] += GMIN
        def stamp(a, b, y):
            ia, ib = ix(a), ix(b)
            if ia >= 0: Y[ia, ia] += y
            if ib >= 0: Y[ib, ib] += y
            if ia >= 0 and ib >= 0: Y[ia, ib] -= y; Y[ib, ia] -= y
        for e in el:
            if e[0] == 'R': stamp(e[2], e[3], 1 / e[4])
            elif e[0] == 'C': stamp(e[2], e[3], s * e[4])
            elif e[0] == 'L': stamp(e[2], e[3], 1 / (s * e[4]) if f else 1e12)
        def vs(k, p, n):
            ip, in_ = ix(p), ix(n)
            if ip >= 0: Y[ip, k] += 1; Y[k, ip] += 1
            if in_ >= 0: Y[in_, k] -= 1; Y[k, in_] -= 1
        winding = {}
        for j, (kind, d) in enumerate(ex):
            k = N + j
            if kind == 'V': vs(k, d[0], d[1]); rhs[k] = 1
            elif kind == 'A':
                _, _, o, a, b = d; vs(k, o, None)
                A = A0 / (1 + s * A0 / (2 * math.pi * GBW))
                if ix(a) >= 0: Y[k, ix(a)] -= A
                if ix(b) >= 0: Y[k, ix(b)] += A
            else:
                winding.setdefault(d[0][1], []).append((k, d[0][2][d[1]]))
        for ref, ws in winding.items():                   # ideal multi-winding transformer, RW per winding
            (k1, (a1, b1, n1)) = ws[0]
            for k, (a, b, nk) in ws:
                if ix(a) >= 0: Y[ix(a), k] += 1
                if ix(b) >= 0: Y[ix(b), k] -= 1
            for k, (a, b, nk) in ws[1:]:                  # n1 (Va-Vb-RW ik) - nk (Va1-Vb1-RW i1) = 0
                for node, sg in ((a, n1), (b, -n1), (a1, -nk), (b1, nk)):
                    if ix(node) >= 0: Y[k, ix(node)] += sg
                Y[k, k] -= n1 * RW; Y[k, k1] += nk * RW
            for k, (a, b, nk) in ws: Y[k1, k] += nk       # ampere-turns sum = 0, on the first winding's row
        x = np.linalg.solve(Y, rhs)
        V = lambda n: 0 if (n is None or ix(n) < 0) else x[ix(n)]
        H.append((V(out[0]) - V(out[1])) / (V(src[0]) - V(src[1])))
    return H, sorted(drop)

def cmd_ac(a):
    opt = {'--in': None, '--out': None, '--board': None, '--set': '', '--close': '', '--gnd': '0V,V+,V-',
           '--f': '10:40000:240', '--csv': None}
    a = list(a)
    for k in opt:
        if k in a: i = a.index(k); opt[k] = a[i + 1]; del a[i:i + 2]
    if len(a) != 1 or not opt['--in'] or not opt['--out']: sys.exit(__doc__)
    sets = dict(kv.split('=', 1) for kv in opt['--set'].split(',') if kv)
    gnd = set(opt['--gnd'].split(','))
    pair = lambda s: (s.split(',') + [None])[:2]
    f0, f1, n = opt['--f'].split(':'); f0, f1, n = float(f0), float(f1), int(n)
    freqs = [f0 * (f1 / f0) ** (i / (n - 1)) for i in range(n)]
    el, open_, notes = elaborate(a[0], opt['--board'], sets, [c for c in opt['--close'].split(',') if c], gnd)
    H, drop = solve(el, pair(opt['--in']), pair(opt['--out']), freqs, gnd)
    lines = [f'# gmk {VERSION} ac | netlist {a[0]} sha256 {sha(a[0], 8)} | board {opt["--board"] or "-"}',
             f'# in {opt["--in"]} out {opt["--out"]} | set {opt["--set"] or "-"} | close {opt["--close"] or "-"} | gnd {opt["--gnd"]}',
             f'# defaults: {"; ".join(notes) or "-"}', f'# replaced by source: {", ".join(drop) or "-"}',
             f'# OPEN (not modelled): {", ".join(open_) or "-"}', 'f_hz,db,deg']
    lines += [f'{f:.6g},{20 * math.log10(max(abs(h), 1e-30)):.5f},{math.degrees(cmath.phase(h)):.3f}' for f, h in zip(freqs, H)]
    txt = '\n'.join(lines) + '\n'
    if opt['--csv']: open(opt['--csv'], 'w').write(txt)
    k = min(range(n), key=lambda i: abs(freqs[i] - 1000))
    db = [20 * math.log10(max(abs(h), 1e-30)) for h in H]
    print('\n'.join(lines[:5]) + f'\n1 kHz {db[k]:+.3f} dB | min {min(db):+.3f} max {max(db):+.3f} dB ({f0:g}-{f1:g} Hz)'
          + (f' -> {opt["--csv"]}' if opt['--csv'] else ''))
    if not opt['--csv']: print(txt[txt.index('f_hz'):], end='')

# ---------------------------------------------------------------- ear
EAR = [  # row, ignore below, fix above (AGENTS.md table; reference values, ABX decides the middle)
    ('Gain/FR rộng băng (1 oct)', 0.1, 0.5),
    ('Đỉnh hẹp', 0.3, 1.0),
    ('Dip hẹp', 0.6, 2.0),
    ('Pha (20 Hz-20 kHz)', 5.0, None),
]
def verdict(x, lo, hi):
    if x < lo: return 'BỎ QUA'
    if hi is not None and x > hi: return 'SỬA'
    return 'GHI (ABX nếu cần)'

def read_fr(p):
    f, d, ph = [], [], []
    for line in open(p):
        if line.startswith('#') or not line.strip() or line[0].isalpha(): continue
        c = [float(x) for x in line.replace(';', ',').split(',')[:3]]
        f.append(c[0]); d.append(c[1]); ph.append(c[2] if len(c) > 2 else None)
    return f, d, ph

def compare_fr(fa, da, pa, fb, db, pb, out):
    import numpy as np
    lo, hi = max(20, fa[0], fb[0]), min(20000, fa[-1], fb[-1])
    g = np.geomspace(lo, hi, 600); L = np.log2(g)
    A = np.interp(L, np.log2(fa), da); B = np.interp(L, np.log2(fb), db); d = B - A
    broad = np.array([d[np.abs(L - l) <= 0.5].mean() for l in L])   # 1-octave box
    nar = d - broad
    rows = [(EAR[0], np.abs(broad).max(), g[np.abs(broad).argmax()]),
            (EAR[1], max(nar.max(), 0), g[nar.argmax()]),
            (EAR[2], max(-nar.min(), 0), g[nar.argmin()])]
    if pa[0] is not None and pb[0] is not None:
        ph = (np.interp(L, np.log2(fa), np.unwrap(np.radians(pa))) - np.interp(L, np.log2(fb), np.unwrap(np.radians(pb))))
        ph = np.degrees((ph + np.pi) % (2 * np.pi) - np.pi)
        rows.append((EAR[3], np.abs(ph).max(), g[np.abs(ph).argmax()]))
    for (name, l, h), x, at in rows:
        v = verdict(x, l, h)
        if name.startswith('Pha') and v != 'BỎ QUA': v = 'SỬA (--sum)' if out.get('sum') else 'GHI (sửa nếu nhánh này cộng Blend)'
        out['rows'].append(f'{name:28s} {x:7.3f} @ {at:7.0f} Hz  {v}')

def wav(p):
    from scipy.io import wavfile
    import numpy as np
    r, x = wavfile.read(p)
    x = x.astype(float) / (np.iinfo(x.dtype).max + 1 if x.dtype.kind == 'i' else 1)
    return r, x if x.ndim == 1 else x[:, 0]

def harmonics(x, r, n=9):
    import numpy as np
    seg = x[len(x) // 4: len(x) // 4 + min(len(x) // 2, r)]
    w = np.hanning(len(seg)); X = np.abs(np.fft.rfft(seg * w))
    k = int(np.argmax(X[5:])) + 5; a, b, c = X[k - 1], X[k], X[k + 1]
    f0 = (k + 0.5 * (a - c) / (a - 2 * b + c)) * r / len(seg)
    t = np.arange(len(seg)) / r
    M = np.column_stack([fn(2 * np.pi * h * f0 * t) for h in range(1, n + 1) for fn in (np.cos, np.sin)] + [np.ones_like(t)])
    co = np.linalg.lstsq(M, seg, rcond=None)[0]
    amp = [math.hypot(co[2 * i], co[2 * i + 1]) for i in range(n)]
    ph = [math.atan2(-co[2 * i + 1], co[2 * i]) for i in range(n)]
    return f0, [20 * math.log10(max(amp[i] / amp[0], 1e-12)) for i in range(1, n)], [ph[i] - (i + 1) * ph[0] for i in range(1, n)]

def cmd_ear(a):
    o = {'rows': [], 'sum': '--sum' in a}
    thd = '--thd' in a; null = None
    a = [x for x in a if x not in ('--sum', '--thd')]
    if '--null' in a: i = a.index('--null'); null = float(a[i + 1]); del a[i:i + 2]
    if len(a) != 2: sys.exit(__doc__)
    print(f'# gmk {VERSION} ear | A {a[0]} | B {a[1]}')
    if a[0].lower().endswith('.csv'):
        compare_fr(*read_fr(a[0]), *read_fr(a[1]), o)
    else:
        import numpy as np
        ra, xa = wav(a[0]); rb, xb = wav(a[1])
        if ra != rb: sys.exit('FAIL sample rates differ')
        n = min(len(xa), len(xb)); xa, xb = xa[:n], xb[:n]
        if thd:
            f0, ha, pa = harmonics(xa, ra); _, hb, pb = harmonics(xb, rb)
            print(f'f0 {f0:.2f} Hz | order: A dBc / B dBc')
            for i, (x, y) in enumerate(zip(ha, hb)):
                h = i + 2; floor = -60 - 20 * math.log10(h * h / 4)      # Shorter n^2/4 order weighting, H2/H3 ~ -60
                sign = h % 2 == 0 and max(x, y) > floor and math.cos(pa[i] - pb[i]) < 0
                v = ('SỬA' if abs(x - y) > 6 or sign else 'BỎ QUA' if max(x, y) < floor or abs(x - y) < 1
                     else 'GHI (ABX nếu cần)')
                o['rows'].append(f'H{h:<2d} {x:7.1f} / {y:7.1f} dBc  (bỏ qua < {floor:5.1f}){"  lệch dấu" if sign else ""}  {v}')
            ea = sum(10 ** (x / 10) for x in ha[::2]); oa = sum(10 ** (x / 10) for x in ha[1::2])
            eb = sum(10 ** (x / 10) for x in hb[::2]); ob = sum(10 ** (x / 10) for x in hb[1::2])
            if max(ea, oa, eb, ob) > 1e-6 and (ea > oa) != (eb > ob): o['rows'].append('Chẵn/lẻ trội đổi chiều  SỬA')
        else:
            from scipy import signal
            res = xb - xa
            depth = 10 * math.log10(max((res ** 2).mean(), 1e-30) / max((xa ** 2).mean(), 1e-30))
            o['rows'].append(f'Null (B-A re A rms)          {depth:7.1f} dB' + (f'  {"PASS" if depth <= null else "FAIL"} (ngưỡng {null:g})' if null is not None else ''))
            f, Pab = signal.csd(xa, xb, ra, nperseg=8192); _, Paa = signal.welch(xa, ra, nperseg=8192)
            _, coh = signal.coherence(xa, xb, ra, nperseg=8192)
            ok = (coh > 0.99) & (Paa > Paa.max() * 1e-8) & (f >= 20)
            if ok.sum() < 20: o['rows'].append('FR: không đủ băng có coherence > 0.99 (cần tín hiệu băng rộng)')
            else:
                Hh = Pab[ok] / Paa[ok]
                compare_fr(list(f[ok]), [0.0] * ok.sum(), [0.0] * ok.sum(), list(f[ok]),
                           list(20 * np.log10(np.abs(Hh))), list(np.degrees(np.angle(Hh))), o)
    print('\n'.join(o['rows']))
    worst = 'SỬA' if any('SỬA' in r or 'FAIL' in r for r in o['rows']) else ('GHI' if any('GHI' in r for r in o['rows']) else 'BỎ QUA')
    print(f'=> {worst}')
    return worst

# ---------------------------------------------------------------- check (done gate)
def section(text, title):
    m = re.search(rf'^## {re.escape(title)}\s*$(.*?)(?=^## |\Z)', text, flags=re.M | re.S)
    return m.group(1) if m else None

def cmd_check(a):
    root = a[a.index('--root') + 1] if '--root' in a else '.'
    given = a[a.index('--decisions') + 1] if '--decisions' in a else None
    out, bad, todo = [], 0, []
    def line(k, v, ok):
        nonlocal bad
        out.append(f'{k:11s} {v}'); bad += ok is False
    # kit integrity + AGENTS copy in the Project
    man = os.path.join(KIT, 'MANIFEST')
    if os.path.exists(man):
        diff = [p for p, h in (l.split() for l in open(man) if l.strip())
                if not os.path.exists(os.path.join(KIT, p)) or sha(os.path.join(KIT, p)) != h]
        diff += sorted({'tools/' + f for f in os.listdir(HERE) if f.endswith('.py')} - {l.split()[0] for l in open(man) if l.strip()})
        line('kit', f'{VERSION} ' + ('MANIFEST ok' if not diff else f'FAIL changed: {" ".join(diff)}'), not diff)
    else: line('kit', f'{VERSION} FAIL no MANIFEST', False)
    ag = os.path.join(root, 'AGENTS.md')
    if os.path.exists(ag):
        v = re.search(r'v(\d+\.\d+\.\d+)', open(ag, encoding='utf8').readline())
        ok = bool(v) and v.group(1) == VERSION
        line('AGENTS.md', ('v' + v.group(1) if v else 'no version') + ('' if ok else f'  FAIL != kit {VERSION}'), ok)
    else: line('AGENTS.md', 'NOT AVAILABLE', None)
    if given:
        dec = os.path.join(root, given)
        if not os.path.exists(dec) and os.path.exists(given): dec = given
        found = [dec] if os.path.exists(dec) else []
    else:
        found = sorted(os.path.join(root, f) for f in os.listdir(root) if re.fullmatch(r'DECISIONS.*\.md', f))
        dec = found[0] if found else None
    if len(found) != 1 or (given and not found):
        line('DECISIONS', ('FAIL not found: ' + given if given else 'FAIL no DECISIONS*.md in ' + root) if not found else
             'FAIL several ledgers (' + ', '.join(os.path.basename(f) for f in found) + '): pass --decisions FILE', False)
        return finish(out, bad, todo)
    line('DECISIONS', os.path.basename(dec) + (' (--decisions)' if given else ''), True)
    text = open(dec, encoding='utf8').read()
    cfg = {}
    for l in (section(text, 'Gate') or '').splitlines():
        m = re.match(r'\s*[-*]?\s*(\w+):\s*(.*)', l)
        if m: cfg[m.group(1)] = [p.strip('`') for p in re.sub(r'<[^>]*>', '', m.group(2)).split()]
    net = cfg.get('netlist', [None])[0] if cfg.get('netlist') else None
    if not net: line('netlist', 'FAIL "## Gate" has no netlist:', False); return finish(out, bad, todo)
    netp = os.path.join(root, net)
    rows = [r for r in re.findall(r'^\|([^\n]*)\|\s*$', section(text, 'Netlist (nguồn duy nhất)') or '', flags=re.M)
            if re.search(r'\b[0-9a-f]{8}\b', r)]
    last = [c.strip() for c in rows[-1].split('|')] if rows else None
    h = sha(netp, 8) if os.path.exists(netp) else None
    ok = bool(h and last and h in rows[-1])
    line('netlist', f'{last[0] if last else "?"} {h or "missing " + net}' + ('' if ok else '  FAIL sha != last row of DECISIONS'), ok)
    def run(tool, *args):
        r = subprocess.run([sys.executable, os.path.join(HERE, tool), *args], capture_output=True, text=True, cwd=root)
        return r.returncode == 0, (r.stdout + r.stderr).strip().splitlines()
    board = (cfg.get('board') or [None])[0]
    golden = (cfg.get('golden') or [None])[0]; reports = cfg.get('reports') or []
    args = [net] + (['--golden', golden] if golden else []) + sum((['--report', r] for r in reports), [])
    ok, o = run('audit_netlist.py', *args)
    line('audit', ('PASS' if ok else 'FAIL') + ' | ' + ' | '.join(x for x in o if x.startswith(('FAIL', 'vs golden', 'reports')))[:400], ok)
    for d in cfg.get('dsp') or []:
        d, at, b = d.rpartition('@') if '@' in d else (d, '', board)
        if at and not b: line('check_sync', f'FAIL "{d}@" has no board name', False); continue
        hdr, _, mp = d.partition('+')
        ok, o = run('check_sync.py', net, hdr, *([mp] if mp else []), *(['--board', b] if b else []))
        fails = [x for x in o if x.startswith(('FAIL', 'AMBIGUOUS'))]
        skip = [x for x in o if x.startswith('SKIPPED')]
        line('check_sync', f'{hdr}{"@" + b if b else ""}: {o[-1] if o else "no output"}'
             + ''.join(f'\n{"":12s}{x}' for x in (fails[:-1][:8] + skip[:8])), ok)
    if not cfg.get('dsp'): line('check_sync', 'NOT RUN (no dsp: in Gate, HW phase)', None)
    req = 0
    for r in reports:
        t = section(open(os.path.join(root, r), encoding='utf8').read(), 'Yêu cầu') or ''
        for row in re.findall(r'^\|([^\n]*)\|\s*$', t, flags=re.M):
            c = [x.strip() for x in row.split('|')]
            if len(c) < 3 or c[0] in ('Yêu cầu', '') or set(c[0]) <= set('-: ') or c[0].startswith('<'): continue
            req += 1; st = c[-1].upper()
            if st not in ('PASS', 'FAIL', 'NOT RUN', 'NOT AVAILABLE') or not c[1] or c[1].startswith('<'):
                line('yêu cầu', f'FAIL {r}: "{c[0]}" needs evidence + PASS/FAIL/NOT RUN/NOT AVAILABLE', False)
            elif st == 'FAIL': line('yêu cầu', f'FAIL {r}: {c[0]}', False)
            elif st != 'PASS': todo.append(f'{st}: {c[0]}')
    if not req: line('yêu cầu', 'FAIL no "## Yêu cầu" row in the reports listed in Gate', False)
    else: out.append(f'{"yêu cầu":11s} {req} rows, {len(todo)} not PASS')
    return finish(out, bad, todo)

def finish(out, bad, todo):
    print(f'== gmk {VERSION} check')
    if todo: print('CHƯA LÀM / KHÁC YÊU CẦU:\n  ' + '\n  '.join(todo))
    print('\n'.join(out)); print('=> ' + ('PASS' if not bad else f'FAIL ({bad})'))
    sys.exit(1 if bad else 0)

# ---------------------------------------------------------------- version / selftest
def cmd_version(_):
    files = ['VERSION'] + sorted('tools/' + f for f in os.listdir(HERE) if f.endswith('.py'))
    if '--write' in _:
        open(os.path.join(KIT, 'MANIFEST'), 'w').write(''.join(f'{p} {sha(os.path.join(KIT, p))}\n' for p in files))
    print(f'Gear Mod Kit {VERSION}' + (' | MANIFEST written' if '--write' in _ else ''))

def selftest_v041(fx):
    """check_sync: function bodies skipped, gmk:off/on; check: ledger choice, dsp@BOARD. -> number of failures."""
    import shutil, tempfile
    bad = 0
    def ok(name, cond, extra=''):
        nonlocal bad
        print(f'{name}: {"PASS" if cond else "FAIL " + extra}'); bad += not cond
    d = tempfile.mkdtemp()
    open(os.path.join(d, 'a.net'), 'w').write('.section MAIN 1\nR1 R 10k 1=A 2=B\nR3 R 3k3 1=B 2=C\nC1 C 100n 1=C 2=0V\n')
    def sync(body):
        open(os.path.join(d, 'a.h'), 'w').write(body)
        r = subprocess.run([sys.executable, os.path.join(HERE, 'check_sync.py'), os.path.join(d, 'a.net'), os.path.join(d, 'a.h'),
                            '--board', 'MAIN'], capture_output=True, text=True)
        return r.returncode, r.stdout
    base = 'constexpr double R1 = 10000.0;\nconstexpr double R3 = 3300.0;\n'
    loc = 'inline double f(double x) {\n const double R3 = 1.0; const double C1 = 5e-9; return x * R3;\n}\nconstexpr double K = []{ constexpr double R1 = 9.0; return R1; }();\n'
    rc, o = sync(base + loc)
    ok('check_sync local R3/C1 in function bodies ignored', rc == 0 and '2 constants checked' in o, o.strip().splitlines()[-1])
    rc, o = sync(base + 'constexpr double R3x = 1.0;\nstruct S { static constexpr double C1 = 5e-9; };\n')
    ok('check_sync struct-scope constant still checked', rc == 1 and 'FAIL C1 = 5e-09' in o, o)
    rc, o = sync(base + 'constexpr double kTab[2]{10000.0, 3300.0};\n')
    ok('check_sync array brace-init still SHADOW', rc == 1 and 'SHADOW kTab' in o, o)
    rc, o = sync(base + '// gmk:off generated by gen.py\nconstexpr double kG[2] = {10000.0, 3300.0};\n// gmk:on\n')
    ok('check_sync gmk:off hides + reports lines', rc == 0 and 'SKIPPED' in o and o.strip().endswith('1 lines skipped (gmk:off)'), o)
    for name, body in (('no reason', '// gmk:off\nconstexpr double kG[1]={10000.0};\n// gmk:on\n'),
                       ('unclosed', '// gmk:off why\nconstexpr double kG[1]={10000.0};\n'), ('stray on', '// gmk:on\n')):
        rc, o = sync(base + body)
        ok(f'check_sync gmk marker {name} = FAIL', rc == 1 and 'FAIL gmk marker' in o, o)
    demo = os.path.join(fx, 'demo')
    if not os.path.isdir(demo): return bad
    t = os.path.join(d, 'proj'); os.makedirs(t)
    for sub in ('demo', 'ts500_r2', 'ts500_golden'): shutil.copytree(os.path.join(fx, sub), os.path.join(t, sub))
    pr = os.path.join(t, 'demo')
    def chk(*args):
        r = subprocess.run([sys.executable, __file__, 'check', '--root', pr, *args], capture_output=True, text=True)
        return r.returncode, r.stdout
    os.rename(os.path.join(pr, 'DECISIONS.md'), os.path.join(pr, 'DECISIONS_70s.md'))
    rc, o = chk()
    f = [l for l in o.splitlines() if 'FAIL' in l and not l.startswith(('kit', '=>'))]
    ok('check auto-detects the only DECISIONS*.md', 'DECISIONS   DECISIONS_70s.md' in o and not f, '; '.join(f))
    rc, o = chk('--decisions', 'DECISIONS_70s.md')
    ok('check --decisions FILE', '(--decisions)' in o and 'net_consts.h@MAIN: PASS' in o, o)
    shutil.copy(os.path.join(pr, 'DECISIONS_70s.md'), os.path.join(pr, 'DECISIONS_80s.md'))
    rc, o = chk()
    ok('check two ledgers without --decisions = FAIL', 'several ledgers' in o and rc == 1, o)
    rc, o = chk('--decisions', 'DECISIONS_80s.md')
    ok('check --decisions picks among several', 'DECISIONS_80s.md (--decisions)' in o and 'several' not in o, o)
    rc, o = chk('--decisions', 'nope.md')
    ok('check --decisions missing file = FAIL', 'not found: nope.md' in o and rc == 1, o)
    p = os.path.join(pr, 'DECISIONS_80s.md'); txt = open(p, encoding='utf8').read()
    open(p, 'w', encoding='utf8').write(txt.replace('- board: MAIN', '- board: WRONG'))
    rc, o = chk('--decisions', 'DECISIONS_80s.md')
    ok('check Gate board WRONG without @ = FAIL', rc == 1 and 'generated for board MAIN' in o, o)
    open(p, 'w', encoding='utf8').write(txt.replace('- board: MAIN', '- board: WRONG').replace('net_consts.h\n', 'net_consts.h@MAIN\n', 1))
    rc, o = chk('--decisions', 'DECISIONS_80s.md')
    ok('check dsp header@BOARD overrides Gate board', 'net_consts.h@MAIN: PASS' in o, o)
    return bad

def cmd_selftest(_):
    """Analytic checks of ac (no fixture needed): non-inverting RC stage, ideal 1:2 transformer, inverting summer."""
    import tempfile
    net = """.section T 1
U1 OPA2134 OPA2134 1=VO 2=FB 3=IN 4=V- 5=0V 6=0V 7=NC 8=V+
R1 R 1k 1=FB 2=G
C1 C 10n 1=G 2=0V
R2 R 5k6 1=FB 2=VO
C2 C 220p 1=FB 2=VO
T1 XFMR 1:2 P_TOP=VO P_BOTTOM=0V S_TOP=SEC S_BOTTOM=0V
R3 R 600R 1=SEC 2=0V
P1 POT 10k HI=VO W=WIP LO=0V
R4 R 100k 1=WIP 2=0V
"""
    p = os.path.join(tempfile.mkdtemp(), 't.net'); open(p, 'w').write(net)
    fs = [10, 100, 1e3, 1e4, 3e4]; bad = 0
    def g(s):                                             # same finite-gain op-amp as the solver: A / (1 + A / G)
        G = 1 + 5600 / (1 + s * 5600 * 220e-12) / (1000 + 1 / (s * 10e-9)); A = A0 / (1 + s * A0 / (2 * math.pi * GBW))
        return A / (1 + A / G)
    par = 1 / (1 / 3000 + 1 / 1e5)
    for out, x, ref in (('VO', 0.5, g), ('SEC', 0.5, lambda s: 2 * g(s)), ('WIP', 0.3, lambda s: g(s) * par / (7000 + par))):
        el, _, _ = elaborate(p, 'T', {'P1': x}, [], {'0V', 'V+', 'V-'})
        H, _ = solve(el, ('IN', None), (out, None), fs, {'0V', 'V+', 'V-'})
        err = max(abs(20 * math.log10(abs(h) / abs(ref(2j * math.pi * f)))) for h, f in zip(H, fs))
        print(f'ac {out:4s} max |error| vs closed form {err:.2e} dB'); bad += err > 1e-3
    fx = os.path.join(os.path.dirname(KIT), 'fixtures')
    if os.path.isdir(os.path.join(fx, 'demo')):           # regression on the shipped fixtures (kit line ignored)
        r = subprocess.run([sys.executable, __file__, 'check', '--root', os.path.join(fx, 'demo')], capture_output=True, text=True)
        f = [l for l in r.stdout.splitlines() if 'FAIL' in l and not l.startswith(('kit', '=>'))]
        print(f'check demo {"PASS" if not f else "FAIL " + "; ".join(f)} (kit/MANIFEST line not judged here)'); bad += bool(f)
        r = subprocess.run([sys.executable, os.path.join(HERE, 'check_sync.py'), os.path.join(fx, 'ts500_r2/TS500.net'),
                            os.path.join(fx, 'vdl542t_0_8_2/ModelData.h'), os.path.join(fx, 'vdl542t_0_8_2/sync_map.tsv'),
                            '--board', 'MAIN'], capture_output=True, text=True)
        last = r.stdout.strip().splitlines()[-1]
        ok = r.returncode == 1 and last.endswith('44 constants checked, 22 shadow, 22 mismatch')
        print(f'check_sync 542 0.8.2 expects 44 checked + 22 SHADOW: {"PASS" if ok else "FAIL (" + last + ")"}'); bad += not ok
    bad += selftest_v041(fx)
    print('selftest ' + ('PASS' if not bad else 'FAIL')); sys.exit(1 if bad else 0)

if __name__ == '__main__':
    cmds = {'check': cmd_check, 'ac': cmd_ac, 'ear': cmd_ear, 'version': cmd_version, 'selftest': cmd_selftest}
    if len(sys.argv) < 2 or sys.argv[1] not in cmds: sys.exit(__doc__)
    cmds[sys.argv[1]](sys.argv[2:])
