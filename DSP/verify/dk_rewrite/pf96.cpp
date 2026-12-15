#include <cstdio>
#include <vector>
#include <cmath>
#include "/tmp/v3/tree/DSP/p4b/fa38.h"
int main(int argc,char**argv){ double amp=atof(argv[1]); int os=atoi(argv[2]);
  FILE*f=fopen("/tmp/a/br/DSP/verify/out4b/in.f64","rb"); std::vector<double> x(300000); size_t n=fread(x.data(),8,x.size(),f); x.resize(n);
  fa38::Fa38 m; m.build(48000.0*os,20183.0); std::vector<double> y;
  for(size_t i=0;i+1<n;++i) for(int k=0;k<os;++k){ double v=(x[i]+(x[i+1]-x[i])*k/(double)os)*amp; y.push_back(m.proc(v)); }
  FILE*g=fopen(argv[3],"wb"); fwrite(y.data(),8,y.size(),g); fclose(g); }
