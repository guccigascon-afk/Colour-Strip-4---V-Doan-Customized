#!/usr/bin/env python3
"""render_ab.py — bộ render nghe A/B oracle 4a (strip_cli, 48 kHz, OS 8x = 384 kHz trong). 0 dBFS = +18 dBu.
Nguồn: loop tổng hợp baseline (colourstrip3 renders_70s_0.2.0/00_dry.wav, mono 48 kHz 24 s, đỉnh ≈ -2,5 dBFS) — chỉ là vật liệu thử, không phải mốc HW.
Mọi file (trừ 00) khớp RMS với 00_dry (so cùng loudness). Ghi trước: cặp 02/08 (fit 2N5458 BẬT/TẮT) là cặp quyết định — nghe ra khác thì lớp fit
giữ thành công tắc có tên ở plugin (mặc định BẬT = HW chọn); không nghe ra thì 4b được phép bỏ công tắc. Các file còn lại để nghe theo sound brief.
Ra: DSP/verify/renders/*.wav (float32) + render_ab.log
"""
import concurrent.futures as cf, math, os, subprocess, sys, tempfile, wave
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); DSP = os.path.dirname(HERE)
EXE = os.path.join(DSP, 'build', 'strip_cli.exe'); OUT = os.path.join(HERE, 'renders'); os.makedirs(OUT, exist_ok=True)
SRC = r'C:\Users\batroc\Desktop\DSP Proj in prog\DIYRE DSP\colourstrip3 - 70s colour\Claude outputs\renders_70s_0.2.0\00_dry.wav'

SET = [  # tên, tham số strip_cli (eng: slot FA38/Toneloc/Mojo)
    ('01_FA38_solo_n10',        ['--eng', '100', '--knob', '10,0,0']),
    ('02_TL_solo_n0_FST_fit',   ['--eng', '010', '--knob', '0,0,0']),
    ('03_TL_solo_n0_SLO_fit',   ['--eng', '010', '--knob', '0,0,0', '--slo']),
    ('04_Mojo_solo_n10_ASYM_GLUE', ['--eng', '001', '--knob', '0,0,10']),
    ('05_Mojo_solo_n10_ASYM_MOJO', ['--eng', '001', '--knob', '0,0,10', '--mojo']),
    ('06_chain_n0',             ['--eng', '111', '--knob', '0,0,0']),
    ('07_chain_n10',            ['--eng', '111', '--knob', '10,10,10']),
    ('08_TL_solo_n0_FST_typ',   ['--eng', '010', '--knob', '0,0,0', '--nofit']),
]

def read_wav(p):
    w = wave.open(p); n, ch, sw, fs = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate(); b = w.readframes(n); w.close()
    if sw == 4:
        x = np.frombuffer(b, '<i4').astype('f8') / 2 ** 31   # wave chỉ mở PCM; float32 WAVE_FORMAT 3 sẽ lỗi ở wave.open
    else:
        x = np.frombuffer(b, '<i2').astype('f8') / 2 ** 15
    return x.reshape(-1, ch)[:, 0], fs

def write_f32(p, x, fs):   # WAV IEEE float 32 bit mono
    import struct
    d = x.astype('<f4').tobytes()
    with open(p, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + 14 + len(d)) + b'WAVEfmt ' + struct.pack('<IHHIIHHH', 18, 3, 1, fs, fs * 4, 4, 32, 0)
                + b'fact' + struct.pack('<II', 4, len(x)) + b'data' + struct.pack('<I', len(d)) + d)
        # (fmt chunk 18 byte + fact chunk: chuẩn cho float)

def load_src():
    try:
        return read_wav(SRC)
    except Exception:
        import soundfile as sf
        x, fs = sf.read(SRC, dtype='float64', always_2d=True); return x[:, 0], fs

if __name__ == '__main__':
    x, fs = load_src(); rms = lambda v: math.sqrt(np.mean(v ** 2))
    log = [f'nguồn {os.path.basename(SRC)} fs {fs} dài {len(x) / fs:.1f} s đỉnh {20 * math.log10(np.max(abs(x))):.2f} dBFS RMS {20 * math.log10(rms(x)):.2f} dBFS (0 dBFS = +18 dBu)']
    write_f32(os.path.join(OUT, '00_dry.wav'), x, fs)
    tmp = tempfile.mkdtemp(); fi = os.path.join(tmp, 'in.f64'); x.astype('f8').tofile(fi)
    def one(job):
        name, a = job; fo = os.path.join(tmp, name + '.f64')
        r = subprocess.run([EXE, str(fs), fi, fo, *a], capture_output=True, text=True)
        y = np.fromfile(fo); g = rms(x) / rms(y)
        write_f32(os.path.join(OUT, name + '.wav'), y * g, fs)
        return f'{name:30s} {" ".join(a):40s} gain thô {20 * math.log10(1 / g):+6.2f} dB, khớp RMS {20 * math.log10(g):+6.2f} dB | đỉnh sau khớp {20 * math.log10(np.max(abs(y * g))):+.2f} dBFS | {r.stderr.strip()}'
    sel = [s for s in SET if not sys.argv[1:] or s[0][:2] in sys.argv[1:]]
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        for line in ex.map(one, sel): print(line, flush=True); log.append(line)
    with open(os.path.join(HERE, 'render_ab.log'), 'w', encoding='utf-8') as f: f.write('\n'.join(log) + '\n')
