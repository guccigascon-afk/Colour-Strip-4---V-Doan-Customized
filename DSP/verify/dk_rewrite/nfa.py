import numpy as np, subprocess, time
m=np.fromfile('/tmp/a/br/DSP/verify/out4b/in.f64')[:300000]
x4=np.interp(np.arange(0,len(m)-1,0.25),np.arange(len(m)),m)
def run(w,x,tag):
    x.astype('<f8').tofile(tag+'.in'); t=time.time(); subprocess.run([f'./drv{w}','fa','0',tag+'.in',tag+w+'.out'],check=True); return np.fromfile(tag+w+'.out'),time.time()-t
for amp in (0.5,2.0,5.0,10.0):
    x=x4*amp; o,to=run('O',x,'nf'); n,tn=run('N',x,'nf'); s=slice(48000,None)
    d=n[s]-o[s]; print('amp %.1f V (pk %.2f V): null %.1f dB, level %.3f dB, time O %.1f s N %.1f s -> %.2f us/solve'%(amp,np.abs(x).max(),20*np.log10(np.std(d)/np.std(o[s])),20*np.log10(np.std(n[s])/np.std(o[s])),to,tn,tn/len(x)*1e6))
