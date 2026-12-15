exec(open('m.py').read().split('jobs=')[0])
pk=lambda d:np.sqrt(2)*10**(d/20)
for f in (40,80):
    for dbu in (0,8,12,16):
        a=np.sqrt(2)*.7746*10**(dbu/20); t=np.arange(int(3*FS))/FS; x=np.where((t>.3)&(t<.6),a*np.sin(2*np.pi*f*t),0)+.01*np.sin(2*np.pi*1000*t)
        o=run('O','fa',x,0,f'fb{f}{dbu}'); n=run('N','fa',x,0,f'fb{f}{dbu}')
        for nm,(lo,hi) in (('burst',(.3,.6)),('tail',(.61,1.6))):
            s=slice(int(lo*FS),int(hi*FS)); d=n[s]-o[s]
            print(f'FA burst {f}Hz +{dbu}dBu {nm:5s} null {20*np.log10(np.sqrt(np.mean(d**2))/np.sqrt(np.mean(o[s]**2))):6.1f} dB | DC drift O {np.mean(o[int(.65*FS):int(.75*FS)]):+.4f} N {np.mean(n[int(.65*FS):int(.75*FS)]):+.4f} V',flush=True)
imp=np.zeros(2*FS); imp[0]=0.05
o=run('O','fa',imp,0,'fr'); n=run('N','fa',imp,0,'fr'); O=np.fft.rfft(o); Nn=np.fft.rfft(n); f=np.fft.rfftfreq(len(o),1/FS)
print('FA FR (N-O) dB:',' '.join(f'{fr}Hz:{db(abs(Nn[np.argmin(abs(f-fr))]))-db(abs(O[np.argmin(abs(f-fr))])):+.2f}' for fr in (10,20,40,100,1000,5000,10000,16000,20000)))
