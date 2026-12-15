import numpy as np, subprocess
FS=192000
def run(w,x,tag):
    x.astype('<f8').tofile(tag+'.in'); subprocess.run([f'./drv{w}','fa','0',tag+'.in',tag+w+'.out'],check=True); return np.fromfile(tag+w+'.out')
for f in (100,1000,10000):
    for A in (0.3,1,2,3,4,6,8):
        t=np.arange(int(1.0*FS))/FS; x=A*np.sin(2*np.pi*f*t)
        o=run('O',x,'ln'); l=run('L',x,'ln'); s=slice(int(.5*FS),None)
        d=l[s]-o[s]; print(f'{f:5d} Hz peak {A:4.1f} V ({20*np.log10(A/np.sqrt(2)/0.7746):+5.1f} dBu): lin-vs-oracle null {20*np.log10(np.sqrt(np.mean(d**2))/np.sqrt(np.mean(o[s]**2))):6.1f} dB',flush=True)
