# alias4b.py — DSP 4b: kiểm aliasing ở mức dùng thường. Sine 9,1 kHz (-12 dBFS ≈ +6 dBu, và -2 dBFS), chuỗi nấc 10, sản phẩm (--product).
# Đo: tổng năng lượng thành phần không phải hài (alias) trong 20 Hz–20 kHz, dBc so với hài bậc 1. FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c
import os, subprocess, sys, numpy as np
H = os.path.dirname(os.path.abspath(__file__)); D = os.path.dirname(H); O = os.path.join(H, 'out4b')
FS = 48000; F0 = 9100.0; N = FS * 2
exe = os.path.join(D, 'build', 'strip4b_cli.exe')
extra = sys.argv[1:] or ['--product']
lines = [f'# alias4b | {" ".join(extra)} | sine {F0} Hz, 2 s, fs {FS}, chuỗi --eng 111 --knob 10,10,10']
for lvl in (-12.0, -2.0):
    t = np.arange(N) / FS; x = 10 ** (lvl / 20) * np.sin(2 * np.pi * F0 * t)
    pi, po = os.path.join(O, 'alias_in.f64'), os.path.join(O, 'alias_out.f64'); x.tofile(pi)
    r = subprocess.run([exe, str(FS), pi, po, '--eng', '111', '--knob', '10,10,10'] + extra, capture_output=True, text=True)
    y = np.fromfile(po)[FS // 2:]; w = np.blackman(len(y)); Y = np.abs(np.fft.rfft(y * w)) ** 2; f = np.fft.rfftfreq(len(y), 1 / FS)
    harm = np.zeros_like(f, bool)
    for k in range(1, 3):
        harm |= np.abs(f - k * F0) < 30
    band = (f > 20) & (f < 20000)
    p1 = Y[np.abs(f - F0) < 30].sum(); pa = Y[band & ~harm].sum()
    k = np.argmax(np.where(band & ~harm, Y, 0))
    lines.append(f'{lvl:+.0f} dBFS: alias+nhiễu {10 * np.log10(pa / p1):6.1f} dBc, đỉnh lớn nhất {10 * np.log10(Y[k] / p1):6.1f} dBc @ {f[k]:.0f} Hz | {r.stderr.strip().split("|")[-1] if r.stderr else ""}')
txt = '\n'.join(lines); print(txt); open(os.path.join(O, 'alias4b.txt'), 'w', encoding='utf-8').write(txt + '\n')
