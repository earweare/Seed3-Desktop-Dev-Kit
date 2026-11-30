#pragma once
#include <cmath>
#include <cstdint>
// Independent excitation signals, not a fully coupled bow/string simulation.
struct Exciter {
 uint32_t rng=1234567;
 float age=10.f,phase=0.f,velocity=1.f,lp=0.f,previousNoise=0.f;
 float amplitude=0.f,grainEnv=0.f,grainClock=0.f,grainPolarity=1.f;
 float duration=.1f,color=.5f,pitch=220.f,decay=0.999f,env=0.f;
 float noise(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)*(2.f/16777215.f)-1.f;}
 void trigger(float v){age=0;phase=0;velocity=v;env=1.f;grainClock=1.f;grainEnv=0.f;}
 void control(float d,float c,float hz){
  duration=.004f*powf(500.f,d); color=c; pitch=fmaxf(15.f,fminf(8000.f,hz));
  decay=expf(-1.f/(48000.f*duration));
 }
 float process(int mode,bool gate){
  constexpr float dt=1.f/48000.f, pi=3.14159265359f;
  float t=age;age=fminf(age+dt,100.f);
  float n=noise();lp+=(.012f+.65f*color*color)*(n-lp);
  float high=n-lp;float diff=n-previousNoise;previousNoise=n;
  phase+=pitch*dt;phase-=floorf(phase);
  float y=0.f;
  switch(mode){
  case 1: // one-sample impulse, independent of duration
    y=t<dt*.5f?1.f:0.f;break;
  case 2: // broadband breath / noise burst
    y=(.9f*lp+.2f*color*high)*env;break;
  case 3: { // finite displacement release, zero-mean differentiated pulse
    float length=.0007f+.018f*duration/2.f;
    float x=t/length;
    if(x<1.f)y=sinf(2.f*pi*x)*sinf(pi*x)*(.8f+.2f*color);
    break;
  }
  case 4: { // single rounded contact force, no sustained pitched oscillator
    float contact=.00025f+(1.f-color)*(1.f-color)*(.008f+.020f*duration/2.f);
    float x=t/contact;
    if(x<1.f){float s=sinf(pi*x);y=s*s*(.9f+.1f*color*high);}
    break;
  }
  case 5: { // sustained stick-slip-inspired excitation with slow pressure ramp
    bool hold=gate||t<duration;
    float target=hold?1.f:0.f;
    amplitude+=(target-amplitude)*(hold?.00035f:.0007f);
    float edge=.03f+.30f*(1.f-color);
    float slip=phase<edge?1.f-phase/edge:-(phase-edge)/(1.f-edge);
    y=amplitude*(.55f*slip+.25f*lp+.15f*color*diff);
    break;
  }
  case 6: { // asynchronous stochastic grains, independent of note frequency
    grainClock+= (8.f+150.f*color*color)*dt;
    if(grainClock>=1.f){grainClock-=1.f;grainEnv=1.f;grainPolarity=n<0?-1.f:1.f;}
    grainEnv*=.985f+.013f*(1.f-color);
    y=grainPolarity*grainEnv*(.5f+.5f*lp)*env;
    break;
  }
  }
  if(mode!=5) amplitude*=.9993f;
  env*=decay;
  return .8f*velocity*y;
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
