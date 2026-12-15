#include <cstdio>
#include <cmath>
#include <chrono>
#include "/tmp/v3/tree/DSP/p4b/fa38.h"
int main(int c,char**v){ double f=atof(v[1]); for(double A: {4.0,8.0,12.0,16.0,24.0,40.0}){ fa38::Fa38 m; m.build(192000.0,20183.0); long n=192000/2; auto t0=std::chrono::steady_clock::now(); double mx=0;
  for(long i=0;i<n;++i){ double y=m.proc(A*sin(2*M_PI*f*i/192000.0)); mx=fmax(mx,fabs(y)); }
  double dt=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/n;
  printf("%5.0f Hz A=%4.0f V: %.2f us/solve iters %.2f slow %.2f fails %d max out %.2f\n",f,A,dt,(double)m.c.iters()/n,(double)m.nSlow/n,m.c.failCount(),mx); } }
