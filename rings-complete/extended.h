#pragma once
#include <cmath>
#include <cstdint>
struct Exciter {
 uint32_t rng=1234567; float age=10.f, phase=0.f, velocity=1.f, lp=0.f;
 float noise(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)*(2.f/16777215.f)-1.f;}
 void trigger(float v){age=0;phase=0;velocity=v;lp=0;}
 float process(int mode,float duration,float color,float pitch,bool gate){
  const float dt=1.f/48000.f;float t=age;age+=dt;float n=noise();lp+=(.015f+.8f*color)*(n-lp);
  float seconds=.002f*powf(1000.f,duration);float e=expf(-t/seconds);float y=0;
  phase+=pitch*dt;phase-=floorf(phase);
  switch(mode){
  case 1:y=t<dt*1.5f?1.f:0.f;break;
  case 2:y=lp*e;break;
  case 3:y=(lp-.5f*n)*e;break;
  case 4:y=sinf(6.2831853f*phase)*expf(-t/(seconds*.2f))+.2f*lp*e;break;
  case 5:y=(gate?1.f:e)*(.7f*sinf(6.2831853f*phase)+.3f*lp);break;
  case 6:y=lp*e*(phase<.12f?1.f:0.f);break;
  }return .5f*velocity*y;
 }
};
struct Modulator {
 float phase=0, random=0, smooth=0;uint32_t rng=9876543;
 float tick(int source,float rate,float lag,float env,float velocity){
  float hz=(1.f/600.f)*powf(24000.f,rate);
  phase+=hz/2000.f;if(phase>=1.f){phase-=1.f;rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;random=float(rng>>8)*(2.f/16777215.f)-1.f;}
  float x=0;switch(source){case 0:x=sinf(6.2831853f*phase);break;case 1:x=1.f-4.f*fabsf(phase-.5f);break;case 2:x=2.f*phase-1.f;break;case 3:x=random;break;case 4:x=env;break;case 5:x=velocity;break;}
  float tau=.0005f+20.f*lag*lag;smooth+=(1.f-expf(-.0005f/tau))*(x-smooth);return smooth;
 }
};
