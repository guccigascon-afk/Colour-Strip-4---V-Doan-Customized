#!/usr/bin/env python3
"""BAT42 model from the manufacturer's published typical forward curve (no free tuning).

Source: Vishay BAT42/BAT43 datasheet Rev. 2.2, 12-May-2025, doc 85660, Fig. 2 "Typical Forward Characteristics",
Tj = 25 degC curve (ref/vishay_bat42_85660_rev2.2.pdf). The figure is vector art: the curve path below is copied
verbatim from the PDF content stream (page 2) and mapped with the plot frame drawn in the same stream:
frame x 98.322..245.952 pt = VF 0..1.0 V (linear), y 112.03..245.29 pt = IF 0.01..1000 mA (5 decades, log).
Bezier segments are sampled. Points 0.01..100 mA are fitted to VF = N*Vt*ln(IF/IS + 1) + IF*RS (3 parameters,
least squares, Vt at 300.15 K). Writes spice/bat42_vishay_curve.csv and spice/models_vishayfit.lib.
usage (from MOJO/): python spice/bat42_fit.py
"""
import math, os
import numpy as np
from scipy.optimize import least_squares

HERE = os.path.dirname(os.path.abspath(__file__))
OX, OY = 221.07, 226.65          # 'cm' origin of the 25 degC (blue, CMYK .832 .422 0 0) path
PATH = """0 0 m|-5.304 -2.188 l|-10.367 -4.492 l|-15.672 -6.681 l|-21.459 -8.869 l|-35.852 -14.111 -50.593 -16.893 -62.81 -26.838 c
-65.342 -29.026 l|-67.632 -31.33 l|-73.154 -37.142 -76.927 -44.05 -80.049 -51.371 c|-81.013 -53.56 l|-81.978 -55.864 l
-82.822 -58.052 l|-88.762 -73.505 -93.868 -89.331 -99.097 -105.05 c|-99.82 -107.23 l|-100.66 -109.42 l|-101.39 -111.73 l
-102.11 -113.92 l|-107.09 -129.56 -112.54 -145.05 -116.82 -160.91 c|-117.3 -163.1 l|-117.9 -165.29 l
-121.92 -181.52 -122.58 -197.83 -122.61 -214.47 c|-122.73 -216.89 l|-122.73 -221.27 l"""
X0, XW, Y0, YD = 98.322, 147.63, 112.03, 133.26 / 5

def curve():
    pts, cur = [], None
    for seg in PATH.replace('\n', '|').split('|'):
        p = seg.split(); v = [float(a) for a in p[:-1]]
        if p[-1] in 'ml': cur = (v[0], v[1]); pts.append(cur); continue
        x0, y0 = cur
        for k in range(1, 9):
            t = k / 8; u = 1 - t
            pts.append((u**3*x0 + 3*u*u*t*v[0] + 3*u*t*t*v[2] + t**3*v[4], u**3*y0 + 3*u*u*t*v[1] + 3*u*t*t*v[3] + t**3*v[5]))
        cur = (v[4], v[5])
    return [((OX + x - X0) / XW, 10 ** ((OY + y - Y0) / YD - 2) * 1e-3) for x, y in pts]   # (VF V, IF A)

def at(P, I):
    for (v1, i1), (v2, i2) in zip(P, P[1:]):
        if min(i1, i2) <= I <= max(i1, i2) and i1 != i2:
            f = (math.log10(I) - math.log10(i1)) / (math.log10(i2) - math.log10(i1)); return v1 + f * (v2 - v1)

if __name__ == '__main__':
    P = curve()
    I = np.array([0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 20, 50, 100]) * 1e-3
    V = np.array([at(P, i) for i in I])
    Vt = 1.380649e-23 * 300.15 / 1.602176634e-19
    f = lambda p, i: p[1] * Vt * np.log(i / 10 ** p[0] + 1) + i * p[2]
    r = least_squares(lambda p: f(p, I) - V, [-7.2, 1.05, 3.0])
    IS, N, RS = 10 ** r.x[0], r.x[1], r.x[2]
    with open(os.path.join(HERE, 'bat42_vishay_curve.csv'), 'w', encoding='utf-8') as fo:
        fo.write('# Vishay BAT42 Rev2.2 Fig.2 Tj=25C, digitized from PDF vector path; model = fitted Shockley+RS\n')
        fo.write('if_mA,vf_plot_V,vf_model_V,err_mV\n')
        fo.writelines(f'{i*1e3:g},{v:.4f},{f(r.x, i):.4f},{(f(r.x, i)-v)*1e3:+.2f}\n' for i, v in zip(I, V))
    lib = (f'* BAT42 (DO-35) | IS N RS fitted to Vishay datasheet 85660 Rev.2.2 Fig.2 typical forward curve, Tj=25 C,\n'
           f'* 0.01..100 mA (spice/bat42_fit.py; rms {1e3*np.sqrt(np.mean(r.fun**2)):.1f} mV, max {1e3*abs(r.fun[:-2]).max():.1f} mV over 0.01..20 mA).\n'
           f'* CJO/M/VJ/EG/XTI/BV taken from the ST vendor card (C(1V) = 7.2 pF vs Vishay CD 7 pF typ), BV/IBV from the 30 V rating.\n'
           f'.MODEL BAT42 D IS={IS:.4e} N={N:.4f} RS={RS:.3f} CJO=13.698E-12 M=.50005 VJ=.38464 EG=.69 XTI=2 BV=30 IBV=100e-6 TT=0\n')
    open(os.path.join(HERE, 'models_vishayfit.lib'), 'w', encoding='utf-8').write(lib)
    print(lib); print(open(os.path.join(HERE, 'bat42_vishay_curve.csv')).read())
