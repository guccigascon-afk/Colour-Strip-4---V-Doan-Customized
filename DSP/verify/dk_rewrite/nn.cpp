#include <cstdio>
#include <cmath>
#include <cstdlib>
#include "/tmp/v3/tree/DSP/p4b/toneloc.h"
int main(int c,char**v){ double amp=atof(v[1]), f=atof(v[2]); toneloc::Toneloc m; m.build(192000.0); m.reset();
 long nan=-1; double mx=0; for(long i=0;i<192000*3;++i){ double y=m.proc(amp*sin(2*M_PI*f*i/192000.0)); if(!std::isfinite(y)){nan=i;break;} mx=fmax(mx,fabs(y)); }
 printf("amp %g f %g: firstNaN %ld max %g fails %ld\n",amp,f,nan,mx,(long)m.c.failCount()); }
