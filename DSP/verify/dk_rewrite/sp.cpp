#include <cstdio>
#include <cmath>
#include <vector>
#include <chrono>
#define private public
#define protected public
#include "/tmp/v3/tree/DSP/p4b/strip.h"
int main(int argc,char**argv){ double lvl=atof(argv[1]);  // dBFS peak-ish for 1k sine
  std::vector<double> m; {FILE*f=std::fopen("/tmp/a/br/DSP/verify/out4b/in.f64","rb"); double b[4096]; size_t n; while((n=std::fread(b,8,4096,f))>0) m.insert(m.end(),b,b+n); std::fclose(f);}
  const double v=strip::Strip::vfs(), fs=48000; strip::Cfg c; c.opt=strip::productOpt(); c.pal.knob[0]=c.pal.knob[1]=c.pal.knob[2]=10; c.mojoMojo=true;
  strip::Strip st; st.prepare(fs,c); const int N=(int)(2*fs); double g=pow(10,lvl/20), acc=0;
  auto t0=std::chrono::steady_clock::now();
  for(int i=0;i<N;++i) acc+=st.run(m[i%m.size()]*g*v);
  double dt=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/N;
  printf("music x%.1f dB: %.2f us/sample | FA slow %ld fails %d iters/solve %.2f | TL slow %ld/%ld fails %d | vfs %.3f\n",lvl,dt,st.fa.nSlow,st.fa.c.failCount(),(double)st.fa.c.iters()/(N*st.os),st.tl.nSlow_,st.tl.nB_,st.tl.c.failCount(),v);
}
