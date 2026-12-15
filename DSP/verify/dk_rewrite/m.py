import numpy as np, subprocess
from concurrent.futures import ThreadPoolExecutor
FS=192000
def run(which,mod,x,slo=0,tag='a'):
    x.astype('<f8').tofile(f'{tag}.in'); subprocess.run([f'./drv{which}',mod,str(slo),f'{tag}.in',f'{tag}{which}.out'],check=True,timeout=900); return np.fromfile(f'{tag}{which}.out')
def harm(y,f,n=5):
    t=np.arange(len(y))/FS; M=np.column_stack([fn(2*np.pi*h*f*t) for h in range(1,n+1) for fn in (np.cos,np.sin)]+[np.ones_like(t)])
    c=np.linalg.lstsq(M,y,rcond=None)[0]; return np.hypot(c[0:2*n:2],c[1:2*n:2])
db=lambda v:20*np.log10(v+1e-15)
def static(mod,f,level,unit):
    pk=np.sqrt(2)*10**(level/20)*(0.7746 if unit=='dBu' else 1.0)
    T=3.0 if mod=='tl' else 1.5
    t=np.arange(int(T*FS))/FS; x=pk*np.sin(2*np.pi*f*t)
    out=[]
    for w in 'ON':
        y=run(w,mod,x,0,f'st_{mod}_{f}_{level}')[-int(.2*FS):]; a=harm(y,f)
        out.append((db(a[0]/pk), db(a[1]/a[0]), db(a[2]/a[0])))
    o,n=out
    return f'{mod} {f:5d} Hz {level:+4d} {unit}: gain O {o[0]:7.2f} N {n[0]:7.2f} (d {n[0]-o[0]:+5.2f}) | H2 {o[1]:6.1f}/{n[1]:6.1f} | H3 {o[2]:6.1f}/{n[2]:6.1f}'
jobs=[('tl',f,l,'dBV') for f in (100,1000,10000) for l in (-30,-22,-19,-16,-10,2)]+[('fa',f,l,'dBu') for f in (100,1000,10000) for l in (0,8,12,16)]
with ThreadPoolExecutor(2) as ex:
    for s in ex.map(lambda j:static(*j),jobs): print(s,flush=True)
