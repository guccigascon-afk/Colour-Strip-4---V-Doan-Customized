#!/usr/bin/env python3
"""verify_modules.py — DSP 4a mốc: oracle từng module (module_cli.exe, fs 384 kHz) so mốc SPICE của HW, cùng fixture/kích thích/phân tích.

Ma trận (ghi trước, mỗi phép đổi quyết định "oracle dịch đúng netlist hay không"):
  FA38   : FR impulse vs spice/out/ac_load23k.csv (gmk ear) ; THD 100 Hz/1 kHz @ -20,-10,0,+10,+12,+14,+16 dBu vs out/thd.csv ;
           burst 40 Hz +12 dBu 300 ms vs out/burst_summary.csv
  TONELOC: step FST 1 kHz -18 -> +2 dBV (1 s..3 s) vs out/step_summary_TL_R3_rel3M3.csv (mốc TL_R3 = TL_R4 ở sidechain, DECISIONS Block 6)
  MOJO   : FR impulse 4 mode vs out/ac_<mode>.csv ; THD 1 kHz 4 mode @ -30,-20,-10,0,+12,+18 dBu vs out/thd.csv ; burst ASYM 2 RL vs out/burst.csv
Quy tắc harmonic = bảng tai AGENTS (như gmk ear --thd). Kết quả: DSP/verify/out/*.csv + verify_modules.txt
usage: python verify_modules.py [fa38|tl|mojo ...]
"""
import concurrent.futures as cf, hashlib, math, os, subprocess, sys, tempfile
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); DSP = os.path.dirname(HERE); ROOT = os.path.dirname(DSP)
CLI = os.path.join(DSP, 'build', 'module_cli.exe'); OUT = os.path.join(HERE, 'out'); os.makedirs(OUT, exist_ok=True)
GMK = os.path.join(ROOT, 'gear_mod_kit', 'tools', 'gmk.py')
FS = 384000.0
dbu = lambda d: 0.7746 * 10 ** (d / 20) * math.sqrt(2)
dbv = lambda d: 10 ** (d / 20) * math.sqrt(2)
sha = lambda p: hashlib.sha256(open(p, 'rb').read()).hexdigest()[:8]
NETS = {'fa38': 'FA38/netlist/FA38_R1.net', 'tl': 'TONELOC/netlist/TL_R4.net', 'mojo': 'MOJO/netlist/MOJO_R1.net'}
LOG = []
def log(s): print(s, flush=True); LOG.append(s)

def run(mod, x, opts=(), ncol=1):
    with tempfile.TemporaryDirectory() as d:
        i, o = os.path.join(d, 'i.f64'), os.path.join(d, 'o.f64')
        np.asarray(x, 'f8').tofile(i)
        r = subprocess.run([CLI, 'run', mod, str(FS), i, o, *opts], capture_output=True, text=True)
        if r.returncode: raise RuntimeError(r.stderr)
        y = np.fromfile(o, 'f8').reshape(-1, ncol)
    return y, r.stderr.strip()

def harm(x, f0, n=7, poly=0):
    t = np.arange(len(x)) / FS
    M = np.column_stack([fn(2 * np.pi * h * f0 * t) for h in range(1, n + 1) for fn in (np.cos, np.sin)] + [t ** k for k in range(poly, -1, -1)])
    c = np.linalg.lstsq(M, x, rcond=None)[0]
    return np.hypot(c[0:2 * n:2], c[1:2 * n:2]), c[-1]

def verdict_h(h, a, b):   # bảng tai AGENTS (gmk ear --thd, không xét pha)
    floor = -60 - 20 * math.log10(h * h / 4)
    if abs(a - b) > 6: return 'SỬA(sàn số)' if max(a, b) < -100 else 'SỬA'   # cả hai < -100 dBc: sàn reltol SPICE / làm tròn, mạch đối xứng
    if max(a, b) < floor or abs(a - b) < 1: return 'BỎ QUA'
    return 'GHI'

def read_csv(p):
    rows = [l.strip().split(',') for l in open(p, encoding='utf-8') if l.strip() and not l.startswith('#')]
    return rows[0], rows[1:]

def fr_impulse(mod, opts, amp, tag, ref_csv, N=1 << 21, col=0, ncol=1):
    x = np.zeros(N); x[0] = amp
    y, info = run(mod, x, opts, ncol)
    H = np.fft.rfft(y[:, col] - y[-1, col] * 0) / amp; f = np.fft.rfftfreq(N, 1 / FS)
    fq = np.logspace(1, math.log10(40000), 241)
    re_, im_ = np.interp(fq, f, H.real), np.interp(fq, f, H.imag)
    p = os.path.join(OUT, f'fr_{tag}.csv')
    with open(p, 'w', encoding='utf-8') as fo:
        fo.write(f'# {NETS[mod]} {sha(os.path.join(ROOT, NETS[mod]))} | DSP 4a oracle impulse {amp:g} V @ {FS:g} Hz | {" ".join(opts)}\nf_hz,db,deg\n')
        fo.writelines(f'{a:.6g},{20 * math.log10(abs(complex(b, c))):.6f},{math.degrees(math.atan2(c, b)):.4f}\n' for a, b, c in zip(fq, re_, im_))
    r = subprocess.run([sys.executable, GMK, 'ear', ref_csv, p], capture_output=True, text=True, encoding='utf-8', errors='replace')
    last = [l for l in r.stdout.splitlines() if l.strip()]
    log(f'[FR {tag}] {info}\n' + '\n'.join('    ' + l for l in last[1:]))
    return last[-1] if last else '?'

# ---------------------------------------------------------------- FA38
def fa38():
    log('== FA38 (FA38_R1 5d585125) fixture RL 23k, Rsrc 0.1, +16 V')
    fr_impulse('fa38', ['--load', '23000'], 0.0436, 'fa38_load23k', os.path.join(ROOT, 'FA38/spice/out/ac_load23k.csv'))
    hdr, ref = read_csv(os.path.join(ROOT, 'FA38/spice/out/thd.csv'))
    REF = {(float(r[0]), float(r[1])): [float(v) for v in r[2:9]] for r in ref}
    jobs = [(f0, lv) for f0 in (100.0, 1000.0) for lv in (-20, -10, 0, 10, 12, 14, 16)]
    def one(j):
        f0, lv = j; vp = dbu(lv); T = 4.0; t = np.arange(int(T * FS)) / FS
        y, info = run('fa38', vp * np.sin(2 * np.pi * f0 * t), ['--load', '23000'])
        a, dc = harm(y[-int(0.25 * FS):, 0], f0)
        return j, [20 * math.log10(a[0] / vp)] + [20 * math.log10(max(v / a[0], 1e-12)) for v in a[1:]]
    rows = []
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        for (f0, lv), m in ex.map(one, jobs):
            s = REF[(f0, lv)]; v = [verdict_h(h, s[h - 1], m[h - 1]) for h in range(2, 8)]
            rows.append([f0, lv] + m + s)
            log(f'  {f0:6g} Hz {lv:+3d} dBu  gain DSP {m[0]:+7.3f} SPICE {s[0]:+7.3f} (Δ {m[0] - s[0]:+.3f} dB) | ' +
                ' '.join(f'H{h} {m[h - 1]:6.1f}/{s[h - 1]:6.1f} {v[h - 2]}' for h in range(2, 8)))
    with open(os.path.join(OUT, 'thd_fa38.csv'), 'w', encoding='utf-8') as fo:
        fo.write('# FA38_R1 5d585125 | DSP 4a oracle vs spice/out/thd.csv (BC557C->BC560C card)\nf_hz,in_dbu,gain_dsp,H2..H7_dsp,gain_spice,H2..H7_spice\n')
        fo.writelines(','.join(f'{x:.4f}' for x in r) + '\n' for r in rows)
    # burst
    T = 2.3; t = np.arange(int(T * FS)) / FS; vp = dbu(12)
    x = np.where(t < 0.3, vp * np.sin(2 * np.pi * 40 * t), 0.0)
    y, info = run('fa38', x, ['--load', '23000', '--probe'], 3)
    o, fbc = y[:, 0], y[:, 2]; i3 = int(0.3 * FS); post = o[i3:]; pk = post[np.argmax(abs(post))]
    dev = fbc[i3:] - fbc[0]; d0 = dev[0]; k = int(np.argmax(abs(dev) <= abs(d0) * math.exp(-1)))
    got = {'out_dc_peak_after_burst_V': pk, 'out_dc_at_0.5s_V': o[int(0.5 * FS)], 'fbc_shift_at_0.3s_V': d0, 'fbc_tau63_s': k / FS}
    _, ref = read_csv(os.path.join(ROOT, 'FA38/spice/out/burst_summary.csv')); R = {r[0]: float(r[1]) for r in ref}
    log(f'[burst FA38] {info}\n' + '\n'.join(f'    {q:28s} DSP {v:+.5f}  SPICE {R[q]:+.5f}' for q, v in got.items()))

# ---------------------------------------------------------------- Toneloc
def tl_step(opts, tag, ref=None):
    T, t1, t2 = 6.0, 1.0, 3.0; t = np.arange(int(T * FS)) / FS
    am = np.where((t > t1) & (t <= t2), dbv(2), dbv(-18))
    y, info = run('tl', am * np.sin(2 * np.pi * 1000 * t), ['--noio', '--probe', *opts], 3)
    ds = y[:, 1]
    w, hop = int(FS * 1e-3), int(FS / 8000); ph = 2 * np.pi * 1000 * t
    env, tc = [], []
    for i in range(0, len(t) - w, hop):
        M = np.column_stack([np.sin(ph[i:i + w]), np.cos(ph[i:i + w]), np.ones(w)])
        c = np.linalg.lstsq(M, ds[i:i + w], rcond=None)[0]; env.append(math.hypot(c[0], c[1])); tc.append(t[i + w - 1])
    env, tc = np.array(env), np.array(tc); inamp = np.where((tc > t1) & (tc < t2), dbv(2), dbv(-18)); gr = 20 * np.log10(env / inamp)
    def settle(ts, te, skip=0.0):   # = toneloc_spice.py settle()
        m = (tc > ts + skip) & (tc < te); g = gr[m]; tt = tc[m] - ts
        final = np.mean(g[-100:]); first = g[0]
        within2 = tt[np.where(np.abs(g - final) > 2.0)[0][-1] + 1] if np.any(np.abs(g - final) > 2.0) else 0.0
        target = first + (final - first) * (1 - math.exp(-1)); idx = np.where((g - target) * np.sign(first - final) <= 0)[0]
        return first, final, within2 * 1e3, (tt[idx[0]] if len(idx) else float('nan')) * 1e3
    a = settle(t1, t2); r = settle(t2, T, w / FS)
    pre = np.mean(gr[(tc > 0.8) & (tc < 1.0)])
    with open(os.path.join(OUT, f'step_{tag}.csv'), 'w', encoding='utf-8') as fo:
        fo.write(f'# TL_R4 1892b2b6 | DSP 4a oracle step {tag}\nt_s,gain_db\n'); fo.writelines(f'{a_:.6f},{b_:.4f}\n' for a_, b_ in zip(tc[::4], gr[::4]))
    log(f'[step {tag}] {info}\n    gain trước bước {pre:+.2f} dB | attack: {a[0]:+.2f} -> {a[1]:+.2f} dB, trong 2 dB {a[2]:.2f} ms, τ63 {a[3]:.3f} ms'
        f' | release: {r[0]:+.2f} -> {r[1]:+.2f} dB, trong 2 dB {r[2]:.0f} ms, τ63 {r[3]:.0f} ms')
    if ref:
        _, rr = read_csv(ref); R = {x[0]: [float(v) for v in x[1:]] for x in rr}
        log(f'    SPICE TL_R3: attack {R["attack"][0]:+.2f} -> {R["attack"][1]:+.2f}, trong 2 dB {R["attack"][2]:.2f} ms, τ63 {R["attack"][3]:.3f} ms'
            f' | release {R["release"][0]:+.2f} -> {R["release"][1]:+.2f}, trong 2 dB {R["release"][2]:.0f} ms, τ63 {R["release"][3]:.0f} ms')
        for k, (dv, sv) in {'attack τ63': (a[3], R['attack'][3]), 'release τ63': (r[3], R['release'][3]), 'release 2 dB': (r[2], R['release'][2])}.items():
            log(f'    {k:14s} lệch {100 * (dv - sv) / sv:+.1f} % ({"PASS" if abs(dv - sv) <= 0.1 * sv else "FAIL"} ±10 %)')
        log(f'    GR cuối bước: lệch {a[1] - R["attack"][1]:+.2f} dB ; gain dưới threshold lệch {r[1] - R["release"][1]:+.2f} dB')

def tl():
    log('== TONELOC (TL_R4 1892b2b6; mốc SPICE TL_R3) fixture Rsrc 0.1, A+ 16 V, đo tại DS (chưa TL_IO_GAIN)')
    tl_step([], 'tl_fst', os.path.join(ROOT, 'TONELOC/spice/out/step_summary_TL_R3_rel3M3.csv'))

# ---------------------------------------------------------------- Mojo
MODES = {'SYM_GLUE': [], 'ASYM_GLUE': ['--asym'], 'SYM_MOJO': ['--mojo'], 'ASYM_MOJO': ['--asym', '--mojo']}
def mojo():
    log('== MOJO (MOJO_R1 97aa8f69) fixture RL 23k, Rsrc 0.1, ±16 V, op-amp ±14 V tanh')
    for m, o in MODES.items():
        fr_impulse('mojo', ['--load', '23000', *o], 0.0436, f'mojo_{m}', os.path.join(ROOT, f'MOJO/spice/out/ac_{m}.csv'))
    _, ref = read_csv(os.path.join(ROOT, 'MOJO/spice/out/thd.csv'))
    REF = {(r[0], float(r[1]), float(r[2])): [float(v) for v in r[3:10]] for r in ref}
    jobs = [(m, lv) for m in MODES for lv in (-30, -20, -10, 0, 12, 18)]
    def one(j):
        m, lv = j; f0 = 1000.0; vp = dbu(lv); T = 0.06; t = np.arange(int(T * FS)) / FS
        y, info = run('mojo', vp * np.sin(2 * np.pi * f0 * t), ['--load', '23000', '--probe', *MODES[m]], 3)
        a, dc = harm(y[-int(4 * FS / f0):, 1], f0)
        return j, [20 * math.log10(a[0] / vp)] + [20 * math.log10(max(v / a[0], 1e-12)) for v in a[1:]]
    rows = []
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        for (m, lv), g in ex.map(one, jobs):
            s = REF[(m, 1000.0, float(lv))]; v = [verdict_h(h, s[h - 1], g[h - 1]) for h in range(2, 8)]
            rows.append([m, lv] + g + s)
            log(f'  {m:9s} {lv:+3d} dBu gain DSP {g[0]:+7.3f} SPICE {s[0]:+7.3f} (Δ {g[0] - s[0]:+.3f}) | ' +
                ' '.join(f'H{h} {g[h - 1]:6.1f}/{s[h - 1]:6.1f} {v[h - 2]}' for h in range(2, 6)))
    with open(os.path.join(OUT, 'thd_mojo.csv'), 'w', encoding='utf-8') as fo:
        fo.write('# MOJO_R1 97aa8f69 | DSP 4a oracle vs spice/out/thd.csv @1 kHz (AMP)\nmode,in_dbu,gain_dsp,H2..H7_dsp,gain_spice,H2..H7_spice\n')
        fo.writelines(r[0] + ',' + ','.join(f'{x:.4f}' for x in r[1:]) + '\n' for r in rows)
    _, ref = read_csv(os.path.join(ROOT, 'MOJO/spice/out/burst.csv'))
    for r in ref:
        m, rl = r[0], float(r[1]); T = 2.3; t = np.arange(int(T * FS)) / FS
        x = np.where(t < 0.3, dbu(12) * np.sin(2 * np.pi * 100 * t), 0.0)
        y, info = run('mojo', x, ['--load', f'{rl:g}', '--probe', *MODES[m]], 3)
        o = y[:, 0]; i3 = int(0.3 * FS); post = o[i3:]; ip = int(np.argmax(abs(post))); pk = post[ip]
        k = int(np.argmax(abs(post[ip:]) <= abs(pk) * math.exp(-1)))
        log(f'[burst {m} RL {rl:g}] thump DSP {pk:+.4f} V SPICE {float(r[4]):+.4f} V | τ63 DSP {k / FS:.3f} s SPICE {float(r[5]):.3f} s')

if __name__ == '__main__':
    sel = sys.argv[1:] or ['fa38', 'tl', 'mojo']
    for s in sel: {'fa38': fa38, 'tl': tl, 'mojo': mojo}[s]()
    with open(os.path.join(OUT, f'verify_{"_".join(sel)}.txt'), 'w', encoding='utf-8') as fo: fo.write('\n'.join(LOG) + '\n')
