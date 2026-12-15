import numpy as np, subprocess
FS=192000
def run(w,x,tag,slo=0):
    x.astype('<f8').tofile(tag+'.in'); subprocess.run([f'./drv{w}','tl',str(slo),tag+'.in',tag+w+'.out'],check=True); return np.fromfile(tag+w+'.out')
for amp in (0.003,0.03,0.3):
  for f in (10,20,40,100,1000):
    T=6.0 if f<=20 else 3.0; t=np.arange(int(T*FS))/FS; x=amp*np.sin(2*np.pi*f*t)
    o=run('O',x,'fq'); n=run('N',x,'fq'); s=slice(int((T-1.0)*FS),None)
    g=lambda y:np.sqrt(np.mean(y[s]**2))/np.sqrt(np.mean(x[s]**2))
    print(f'amp {amp} V {f:5d} Hz: gain O {20*np.log10(g(o)):+6.2f} dB  N {20*np.log10(g(n)):+6.2f} dB  diff {20*np.log10(g(n)/g(o)):+6.2f}',flush=True)
