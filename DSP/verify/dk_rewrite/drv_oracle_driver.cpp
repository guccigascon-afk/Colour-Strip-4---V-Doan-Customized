#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include FA
#include TLH
// usage: drv fa|tl slo(0/1) in.f64 out.f64   (module level, 192 kHz, volts)
int main(int argc,char**argv){
  std::vector<double> x; {FILE*f=std::fopen(argv[3],"rb"); double b[4096]; size_t n; while((n=std::fread(b,8,4096,f))>0) x.insert(x.end(),b,b+n); std::fclose(f);}
  std::vector<double> y(x.size());
  if(!std::strcmp(argv[1],"fa")){ fa38::Fa38 m; m.build(192000.0,20183.0); for(size_t i=0;i<x.size();++i) y[i]=m.proc(x[i]); }
  else { toneloc::Toneloc m; m.build(192000.0); if(std::atoi(argv[2])) m.setSlo(true); m.reset(); for(size_t i=0;i<x.size();++i) y[i]=m.proc(x[i]); }
  FILE*f=std::fopen(argv[4],"wb"); std::fwrite(y.data(),8,y.size(),f); std::fclose(f);
}
