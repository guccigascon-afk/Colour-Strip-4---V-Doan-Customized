#include <cstdio>
#include <cmath>
#include <vector>
#include <chrono>
#define private public
#define protected public
#include "/tmp/v3/tree/DSP/p4b/strip.h"
int main(int argc,char**argv){ int kind=atoi(argv[1]); double lvl=atof(argv[2]); double secs=atof(argv[3]);
  const double v=strip::Strip::vfs(), fs=48000, pi=3.14159265358979; strip::Cfg c; c.opt=strip::productOpt(); c.pal.knob[0]=c.pal.knob[1]=c.pal.knob[2]=10; c.mojoMojo=true;
  strip::Strip st; st.prepare(fs,c); const int N=(int)(secs*fs); double g=pow(10,lvl/20), acc=0; unsigned r=1; std::vector<double> x(N);
  for(int i=0;i<N;++i){ if(kind==1) x[i]=sin(2*pi*1000*i/fs); else if(kind==2) x[i]=.7*sin(2*pi*40*i/fs)+.3*sin(2*pi*3000*i/fs); else { r=r*1103515245u+12345u; x[i]=(double)(r>>16)/32768.0-1.0; } x[i]*=g*v; }
  auto t0=std::chrono::steady_clock::now(); for(int i=0;i<N;++i) acc+=st.run(x[i]);
  double dt=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/N;
  printf("kind %d %.0f dBFS: %.2f us/sample | FA slow %ld fails %d lin %ld iters/solve %.2f | TL fails %d\n",kind,lvl,dt,st.fa.nSlow,st.fa.c.failCount(),st.fa.nLin,(double)st.fa.c.iters()/(N*st.os),st.tl.c.failCount());
}
