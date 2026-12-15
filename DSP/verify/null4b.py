# null4b.py — DSP 4b: null-test product (strip4b_cli) vs oracle (strip_cli) trên cùng excerpt nhạc, mỗi cấu hình. FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c
# Ngưỡng ghi trước (DECISIONS 4b): null <= -40 dB re oracle RMS VÀ gmk ear => BỎ QUA. Oracle cache ở verify/out4b/oracle_*.f64.
# usage: python null4b.py <tag> [--exe build\strip4b_cli.exe] [--extra "--os 2"] [--cfg A,B]   (tag = tên bước, ghi vào out4b/null_<tag>.txt)
import os, sys, subprocess, numpy as np
from scipy.io import wavfile
H = os.path.dirname(os.path.abspath(__file__)); D = os.path.dirname(H); O = os.path.join(H, 'out4b'); os.makedirs(O, exist_ok=True)
GMK = os.path.join(os.path.dirname(D), 'gear_mod_kit', 'tools', 'gmk.py')
FS = 48000; T0, DUR = 2.0, 6.0
UNDO = 10 ** (16.98 / 20)          # 00_dry.wav bị hạ chung -16,98 dB (render_ab.log) -> trả về mức gốc (đỉnh -2,58 dBFS)
NULL = -40.0
CFG = {   # tên: tham số strip_cli (cùng cú pháp cho strip4b_cli)
    'A_chain_n0':        '--eng 111 --knob 0,0,0',
    'B_chain_n10':       '--eng 111 --knob 10,10,10',
    'C_chain_n20_slo_mojo_sym': '--eng 111 --knob 20,20,20 --slo --mojo --sym',
    'D_chain_n10_nofit_mojo':   '--eng 111 --knob 10,10,10 --nofit --mojo',
}

def excerpt():
    p = os.path.join(O, 'in.f64')
    if not os.path.exists(p):
        r, x = wavfile.read(os.path.join(H, 'renders', '00_dry.wav')); assert r == FS
        (x[int(T0 * FS):int((T0 + DUR) * FS)].astype(np.float64) * UNDO).tofile(p)
    return p

def run(exe, args, out):
    r = subprocess.run([exe, str(FS), excerpt(), out] + args.split(), capture_output=True, text=True)
    if r.returncode: sys.exit(f'{exe} FAIL {r.stderr}')
    return r.stderr.strip()

def wav(path_f64, path_wav, g):
    wavfile.write(path_wav, FS, (np.fromfile(path_f64) * g).astype(np.float32))

def main():
    a = sys.argv[1:]; tag = a[0]
    exe = os.path.join(D, 'build', 'strip4b_cli.exe'); extra = ''; cfgs = list(CFG)
    if '--exe' in a: exe = os.path.abspath(a[a.index('--exe') + 1])
    if '--extra' in a: extra = a[a.index('--extra') + 1]
    if '--cfg' in a: cfgs = a[a.index('--cfg') + 1].split(',')
    refx = a[a.index('--refextra') + 1] if '--refextra' in a else None   # tham chiếu = oracle toán học (LU thưa, null -146 dB) + tuỳ chọn này (vd --sub)
    lines = [f'# null4b {tag} | exe {os.path.basename(exe)} {extra} | ref {"oracle" if not refx else "strip4b " + refx} | excerpt 00_dry {T0}-{T0 + DUR} s x{UNDO:.4f} | ngưỡng null {NULL} dB + ear BỎ QUA']
    allok = True
    for c in cfgs:
        of = os.path.join(O, f'oracle_{c}.f64')
        if refx:
            of = os.path.join(O, f'ref_{c}_{refx.replace(" ", "").replace("-", "")}.f64')
            if not os.path.exists(of): lines.append(f'{c} ref: ' + run(exe, CFG[c] + ' ' + refx, of))
        elif not os.path.exists(of):
            lines.append(f'{c} oracle: ' + run(os.path.join(D, 'build', 'strip_cli.exe'), CFG[c], of))
        pf = os.path.join(O, f'prod_{c}.f64')
        info = run(exe, CFG[c] + ' ' + extra, pf)
        x = np.fromfile(of); g = 0.5 / max(np.abs(x).max(), 1e-9)   # cùng hệ số cho cả hai (không cân lại B)
        wav(of, os.path.join(O, f'oracle_{c}.wav'), g); wav(pf, os.path.join(O, f'prod_{c}.wav'), g)
        r = subprocess.run([sys.executable, GMK, 'ear', os.path.join(O, f'oracle_{c}.wav'), os.path.join(O, f'prod_{c}.wav'), '--null', str(NULL)],
                           capture_output=True, text=True, encoding='utf-8')
        y = np.fromfile(pf); mx = np.abs(y - x).max() / max(np.abs(x).max(), 1e-30)
        ok = '=> BỎ QUA' in r.stdout and 'FAIL' not in r.stdout
        allok &= ok
        lines.append(f'## {c}: {"PASS" if ok else "FAIL"} | max|B-A|/max|A| {20 * np.log10(max(mx, 1e-30)):.1f} dB | {info}')
        lines += ['   ' + l for l in r.stdout.strip().splitlines()[1:]]
    lines.append(f'=> {"PASS" if allok else "FAIL"}')
    txt = '\n'.join(lines); print(txt)
    open(os.path.join(O, f'null_{tag}.txt'), 'w', encoding='utf-8').write(txt + '\n')

if __name__ == '__main__':
    main()
