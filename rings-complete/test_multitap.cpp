#include "multitap.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <cmath>
int main(){
 std::vector<float> l(Multitap::N),r(Multitap::N);
 Multitap d;d.Init(l.data(),r.data());
 // Verify interpolation on either side of circular memory boundary.
 d.w=1;l[0]=.2f;l[Multitap::N-1]=.4f;l[Multitap::N-2]=.6f;
 assert(std::fabs(d.read(l.data(),2.5f)-.5f)<1e-5f);
 d.Init(l.data(),r.data());d.w=0;
 float p[8]={.6f,.95f,.5f,1.f,.9f,.8f,1.f,.7f};
 float a=0,b=0,peak=0;unsigned long long samples=0;
 for(int block=0;block<50000;block++){
  if(block==10000)p[0]=1.f;
  if(block==20000)p[3]=0.f;
  if(block==30000)p[3]=1.f;
  d.Control(p,block/10000%4,block>=25000,block>=5000&&block<25000,0);
  for(int j=0;j<24;j++,samples++){
   float in=.4f*std::sin(float(samples%48000)*6.2831853f*220.f/48000.f);
   d.Process(in,-.5f*in,.7f,block>35000&&block<45000,a,b);
   assert(std::isfinite(a)&&std::isfinite(b));peak=std::fmax(peak,std::fmax(std::fabs(a),std::fabs(b)));
   assert(d.w>=0&&d.w<Multitap::N);
  }
 }
 std::printf("Multitap host test: %llu samples, peak %.6f, finite output\n",samples,peak);
}
