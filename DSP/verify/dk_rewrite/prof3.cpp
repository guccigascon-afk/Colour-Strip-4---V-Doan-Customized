#include <cstdio>
#include <chrono>
#include <vector>
#include <cmath>
#include "/tmp/v3/tree/DSP/p4b/toneloc.h"
int main(int argc,char**argv){
  double amp=atof(argv[1]); int slo=atoi(argv[2]); int maxIt=atoi(argv[3]); double tol=atof(argv[4]);
  FILE*f=fopen("/tmp/a/br/DSP/verify/out4b/in.f64","rb"); std::vector<double> x(300000); size_t n=fread(x.data(),8,x.size(),f); x.resize(n);
  toneloc::Toneloc::kB = argc>5?atoi(argv[5]):1; toneloc::Toneloc m; m.build(192000,true,true); m.setSlo(slo); for(auto&r:m.A_){r.maxIt=maxIt;r.tol=tol;} for(auto&r:m.B_){r.maxIt=maxIt;r.tol=tol;}
  std::vector<double> y; auto t0=std::chrono::high_resolution_clock::now(); long cnt=0;
  for(size_t i=0;i+1<n;++i) for(int k=0;k<4;++k){ double v=(x[i]+(x[i+1]-x[i])*k/4.0)*amp; y.push_back(m.proc(v)); ++cnt; }
  double dt=std::chrono::duration<double>(std::chrono::high_resolution_clock::now()-t0).count();
  printf("maxIt %d tol %g: %.3f us/solve iters/solve %.2f fails %d\n",maxIt,tol,dt/cnt*1e6,(double)m.c.iters()/cnt,m.c.failCount());
  FILE*g=fopen("/tmp/v3/r/y.f64","wb"); fwrite(y.data(),8,y.size(),g); fclose(g);
}
