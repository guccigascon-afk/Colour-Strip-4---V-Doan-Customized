import numpy as np,sys
a=np.fromfile('/tmp/v3/r/y.f64'); b=np.fromfile('/tmp/v3/r/yO.f64'); n=min(len(a),len(b)); a=a[:n]; b=b[:n]; s=slice(48000,None)
d=a[s]-b[s]; print('null %.1f dB | rms new %.2f dBV oracle %.2f dBV (%.2f dB)'%(20*np.log10(np.std(d)/np.std(b[s])),20*np.log10(np.std(a[s])),20*np.log10(np.std(b[s])),20*np.log10(np.std(a[s])/np.std(b[s]))))
for i in range(0,len(a)-96000,96000): 
  A=a[i:i+96000];B=b[i:i+96000]; print('%5.2fs null %.1f  lvl err %.2f dB'%(i/192000,20*np.log10(np.std(A-B)/np.std(B)+1e-12),20*np.log10(np.std(A)/np.std(B))))
