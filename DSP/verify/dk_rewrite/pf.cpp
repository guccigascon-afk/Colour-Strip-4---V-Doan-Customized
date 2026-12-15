#include <cstdio>
#include <chrono>
#include <vector>
#include <cmath>
#include "/tmp/v3/tree/DSP/p4b/fa38.h"
int main(int argc,char**argv){
  double amp=atof(argv[1]);
  FILE*f=fopen("/tmp/a/br/DSP/verify/out4b/in.f64","rb"); std::vector<double> x(300000); size_t n=fread(x.data(),8,x.size(),f); if(argc>2) n=atoi(argv[2]); x.resize(n);
  fa38::Fa38 m; m.build(192000,20183.0); if(!m.dcOk){printf("dc FAIL\n");return 1;}
  std::vector<double> y; y.reserve(n*4); auto t0=std::chrono::high_resolution_clock::now(); long cnt=0;
  for(size_t i=0;i+1<n;++i) for(int k=0;k<4;++k){ double v=(x[i]+(x[i+1]-x[i])*k/4.0)*amp; y.push_back(m.proc(v)); ++cnt; }
  double dt=std::chrono::duration<double>(std::chrono::high_resolution_clock::now()-t0).count();
  printf("slow %ld ",m.nSlow); printf("%.3f us/solve iters/solve %.2f fails %d\n",dt/cnt*1e6,(double)m.c.iters()/cnt,m.c.failCount());
  FILE*g=fopen("/tmp/v3/r/yf.f64","wb"); fwrite(y.data(),8,y.size(),g); fclose(g);
}
