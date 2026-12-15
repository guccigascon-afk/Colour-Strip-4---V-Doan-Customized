#define DKR_TRACE
#include <cstdio>
#include <cmath>
#include "/tmp/v3/tree/DSP/p4b/fa38.h"
int main(){ fa38::Fa38 m; m.build(192000.0,20183.0); for(long i=0;i<60000;++i){ double x=12.0*sin(2*M_PI*1000.0*i/192000.0); if(i>=48000+40 && i<48000+46){ m.R_.traceOn=true; m.F_.traceOn=true; printf("sample %ld x %.3f\n",i,x);} else {m.R_.traceOn=false; m.F_.traceOn=false;} m.proc(x);} }
