exec(open('m.py').read().split('jobs=')[0])
pk=lambda d:np.sqrt(2)*10**(d/20)
def env(y,a,f):
    w=max(int(round(FS/f)),192); w=w if f>=1000 else int(round(FS/f)); hop=48
    g=[];tc=[]
    ph=2*np.pi*f*np.arange(len(y))/FS
    for i in range(0,len(y)-w,hop):
        s=slice(i,i+w); M=np.column_stack([np.sin(ph[s]),np.cos(ph[s]),np.ones(w)]); c=np.linalg.lstsq(M,y[s],rcond=None)[0]
        g.append(np.hypot(c[0],c[1])/a[i+w-1]); tc.append((i+w-1)/FS)
    return np.array(tc),db(np.array(g))
def step(slo,base,top,f,t2,T):
    t1=1.0; t=np.arange(int(T*FS))/FS; a=np.where((t>=t1)&(t<t2),pk(top),pk(base)); x=a*np.sin(2*np.pi*f*t)
    res={}
    for w in 'ON':
        y=run(w,'tl',x,slo,f'sp{slo}{base}{top}{f}'); tc,g=env(y,a,f); r=[]
        for lo,hi,skip in ((t1,t2,0),(t2,T,1/f)):
            m=(tc>lo+skip)&(tc<hi); gg=g[m]; tt=tc[m]-lo; fin=np.mean(gg[-200:]); bad=np.where(np.abs(gg-fin)>2)[0]
            r.append((1e3*(tt[bad[-1]+1] if len(bad) else 0), gg.min(), fin))
        res[w]=(r,g,tc)
    o,n=res['O'],res['N']; m=(o[2]>1.0)
    s=f"{'SLO' if slo else 'FST'} {base}->{top} dBV {f} Hz: "
    for i,nm in ((0,'attack'),(1,'release')):
        a_,b_=o[0][i],n[0][i]; s+=f"{nm} O {a_[0]:8.1f} N {b_[0]:8.1f} ms (final gain O {a_[2]:.1f} N {b_[2]:.1f}) | "
    s+=f"max GR-trace diff {np.max(np.abs(o[1][m]-n[1][m])):.1f} dB"
    return s
jobs=[(0,-18,2,1000,3.0,6.0),(1,-18,2,1000,3.0,11.0),(0,-30,-10,1000,3.0,6.0),(1,-30,-10,1000,3.0,11.0),(0,-30,-10,100,3.0,6.0),(0,-18,2,100,3.0,6.0)]
with ThreadPoolExecutor(2) as ex:
    for s in ex.map(lambda j:step(*j),jobs): print(s,flush=True)
def burst(f,slo=0):
    t=np.arange(int(2.5*FS))/FS; a=np.where((t>.5)&(t<.8),pk(2),pk(-30)); x=a*np.sin(2*np.pi*f*t)
    o=run('O','tl',x,slo,f'bt{f}{slo}'); n=run('N','tl',x,slo,f'bt{f}{slo}')
    for nm,(lo,hi) in (('pre',(.3,.5)),('burst',(.5,.8)),('tail',(.82,1.5))):
        s=slice(int(lo*FS),int(hi*FS)); d=n[s]-o[s]
        print(f'TL burst {f}Hz {"SLO" if slo else "FST"} {nm:5s} null {20*np.log10(np.sqrt(np.mean(d**2))/np.sqrt(np.mean(o[s]**2))):6.1f} dB | rms N-O {10*np.log10(np.mean(n[s]**2)/np.mean(o[s]**2)):+.2f} dB | peak O {np.abs(o[s]).max():.3f} N {np.abs(n[s]).max():.3f}')
for f in (40,80): burst(f)
burst(80,1)
for f in (40,80):
    for dbu in (12,16):
        a=np.sqrt(2)*.7746*10**(dbu/20); t=np.arange(int(3*FS))/FS; x=np.where((t>.3)&(t<.6),a*np.sin(2*np.pi*f*t),0)+.01*np.sin(2*np.pi*1000*t)
        o=run('O','fa',x,0,f'fb{f}{dbu}'); n=run('N','fa',x,0,f'fb{f}{dbu}')
        for nm,(lo,hi) in (('burst',(.3,.6)),('tail',(.61,1.6))):
            s=slice(int(lo*FS),int(hi*FS)); d=n[s]-o[s]
            print(f'FA burst {f}Hz +{dbu}dBu {nm:5s} null {20*np.log10(np.sqrt(np.mean(d**2))/np.sqrt(np.mean(o[s]**2))):6.1f} dB | DC drift O {np.mean(o[int(.65*FS):int(.75*FS)]):+.4f} N {np.mean(n[int(.65*FS):int(.75*FS)]):+.4f} V')
# small-signal FR
for mod,lv in (('tl',pk(-30)),('fa',0.1)):
    N=FS; imp=np.zeros(2*N); imp[0]=lv*0.5
    o=run('O',mod,imp,0,'fr'); n=run('N',mod,imp,0,'fr'); O=np.fft.rfft(o); Nn=np.fft.rfft(n); f=np.fft.rfftfreq(len(o),1/FS)
    print(mod,'FR (N-O) dB:',' '.join(f'{fr}Hz:{db(abs(Nn[np.argmin(abs(f-fr))]))-db(abs(O[np.argmin(abs(f-fr))])):+.2f}' for fr in (10,20,40,100,1000,5000,10000,16000,20000)))
