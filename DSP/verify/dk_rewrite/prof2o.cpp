#include <cstdio>
#include <chrono>
#include <vector>
#include <cmath>
#include "/tmp/v2/tree/DSP/src/toneloc.h"
int main(int argc,char**argv){
  double amp=atof(argv[1]); int slo=atoi(argv[2]);
  FILE*f=fopen("/tmp/a/br/DSP/verify/out4b/in.f64","rb"); std::vector<double> x(300000); size_t n=fread(x.data(),8,x.size(),f); x.resize(n);
  toneloc::Toneloc m; m.build(192000,true,true); m.setSlo(slo); if(!m.dcOk){printf("dc FAIL\n");return 1;}
  std::vector<double> y; auto t0=std::chrono::high_resolution_clock::now(); long cnt=0;
  for(size_t i=0;i+1<n;++i) for(int k=0;k<4;++k){ double v=(x[i]+(x[i+1]-x[i])*k/4.0)*amp; y.push_back(m.proc(v)); ++cnt; }
  double dt=std::chrono::duration<double>(std::chrono::high_resolution_clock::now()-t0).count();
  double pk=0; for(double a:y) pk=std::max(pk,std::fabs(a));
  printf("DK TL: %.3f us/solve iters/solve %.2f fails %d peak %.3f ctl %.3f\n",dt/cnt*1e6,0.0,m.c.failCount(),pk,0.0);
  FILE*g=fopen("/tmp/v3/r/yO.f64","wb"); fwrite(y.data(),8,y.size(),g); fclose(g);
}
