#include "multitap.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <cmath>
int main(){
 std::vector<float> l(Multitap::N),r(Multitap::N);
 Multitap d;d.Init(l.data(),r.data());
 // Verify interpolation on either side of circular memory boundary.
 d.w=1;l[0]=.2f;l[Multitap::N-1]=.4f;l[Multitap::N-2]=.6f;l[Multitap::N-3]=.8f;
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
 // Fixed settings, continuous sine, tiny ADC jitter, and multiple ring wraps.
 Multitap steady;steady.Init(l.data(),r.data());
 float q[8]={.7f,.5f,.5f,1.f,.5f,0.f,1.f,1.f};
 float lastA=0,lastB=0,maxJump=0;int transitions=0;
 for(int block=0;block<60000;block++){
  q[0]=.7f+(block%2?.003f:-.003f);
  steady.Control(q,0,false,false,0);
  if(block>100&&steady.xf)++transitions;
  for(int j=0;j<24;j++){
   float in=.2f*std::sin(float((block*24+j)%48000)*6.2831853f*220.f/48000.f);
   steady.Process(in,in,1.f,false,a,b);
   if(block>10000)maxJump=std::fmax(maxJump,std::fmax(std::fabs(a-lastA),std::fabs(b-lastB)));
   lastA=a;lastB=b;
  }
 }
 assert(transitions==0);
 assert(maxJump<.025f);
 std::printf("Stationary delay: 1440000 samples, %d unwanted transitions, peak adjacent step %.6f\\n",transitions,maxJump);
 // A single unmodulated tap must preserve the RMS of high-frequency
 // content in each channel, including opposite-polarity pickups.
 Multitap bright;bright.Init(l.data(),r.data());
 float z[8]={.5f,0.f,.5f,0.f,.5f,0.f,0.f,1.f};
 double inputEnergy=0, leftEnergy=0, rightEnergy=0, errorEnergy=0;
 for(int block=0;block<4000;block++){
  bright.Control(z,0,false,false,0);
  for(int j=0;j<24;j++){
   float in=.2f*std::sin(float((block*24+j)%6)*6.2831853f/6.f);
   bright.Process(in,-in,1.f,false,a,b);
   if(block>2000){inputEnergy+=in*in;leftEnergy+=a*a;rightEnergy+=b*b;errorEnergy+=(a+b)*(a+b);}
  }
 }
 assert(std::fabs(leftEnergy/inputEnergy-1.)<.005);
 assert(std::fabs(rightEnergy/inputEnergy-1.)<.005);
 assert(errorEnergy/inputEnergy<.000001);
 std::printf("8 kHz transparency: L %.6f R %.6f, polarity error %.9f\n",leftEnergy/inputEnergy,rightEnergy/inputEnergy,errorEnergy/inputEnergy);
 std::printf("Multitap host test: %llu samples, peak %.6f, finite output\n",samples,peak);
}
