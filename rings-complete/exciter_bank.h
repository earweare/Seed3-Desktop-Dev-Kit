#pragma once
#include <cmath>
#include <cstdint>
// Independent excitation generator, 48 kHz. No allocation in audio callback.
struct ExciterBank {
 uint32_t rng=1234567;
 float age=100.f,phase=0.f,lp=0.f,lp2=0.f,previous=0.f,env=0.f,amp=0.f,grain=0.f,clock=0.f,polarity=1.f,grainPhase=0.f;
 float p[8]{},duration=.1f,hz=220.f,decay=.999f,variation=1.f,level=0.f;
 int mode=0;
 int hits=0,limitHits=12; float nextHit=0.f,interval=.2f,energy=1.f,hitAge=100.f,hitLength=.002f,particleClock=0.f; bool impact=false, fresh=false;
 float bounceInitial=.2f, restitution=.7f, loss=.2f, particleRate=20.f, particleDuration=1.f;
 float noise(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)*(2.f/16777215.f)-1.f;}
 static float unit(float x){return fmaxf(0.f,fminf(1.f,x));}
 void Control(int m,const float* v,float note){
  if(mode!=m){age=100.f;env=amp=grain=0;hits=0;nextHit=0;hitAge=100.f;impact=false;fresh=false;mode=m;}
  for(int i=0;i<8;i++)p[i]=unit(v[i]);
  duration=.004f*powf(500.f,p[0]);hz=fmaxf(15.f,fminf(8000.f,note));
  decay=expf(-1.f/(48000.f*duration));
 if(m==7){bounceInitial=.020f*powf(50.f,p[0]);restitution=.1f+.89f*p[3];loss=.02f+.78f*p[4];limitHits=2+int(30.999f*p[5]);hitLength=.00025f+.008f*(1.f-p[1])*(1.f-p[1]);}
 if(m==8){particleRate=2.f*powf(100.f,p[0]);particleDuration=.05f*powf(200.f,p[4]);hitLength=.00025f+.015f*p[1]*p[1];}
 }
 void Trigger(){age=phase=0;env=1;clock=1;grain=0;variation=1.f+.35f*p[7]*noise();hits=0;nextHit=0;interval=bounceInitial;energy=1;hitAge=100;particleClock=0;impact=false;fresh=true;}
 float Process(bool gate){
  constexpr float dt=1.f/48000.f,pi=3.14159265359f;
  float t=age;age=fminf(age+dt,100.f);impact=false;
  float n=noise();lp+=(.008f+.85f*p[1]*p[1])*(n-lp);
  float high=n-lp,diff=n-previous;previous=n;
  float pitch=hz*variation;
  phase+=pitch*dt;phase-=floorf(phase);
  float y=0.f;
  switch(mode){
  case 0: break;
  case 1:{ // variable-width shaped impulse
   float len=dt+duration*.025f;
   float x=t/len;
   if(x<1.f){float a=p[3]*.45f;float up=a>0.f?unit(x/a):1.f;float down=1.f-x;
    y=up*down*(1.f-p[4]+p[4]*cosf(2*pi*x*(1.f+3.f*p[5])))*(.7f+.3f*p[1]*high);}
   break;}
  case 2:{ // noise burst with attack, filter resonance and slope
   float attack=.0001f+.15f*p[3]*p[3];float a=unit(t/attack);
   lp2+=(.01f+.7f*p[1]*p[1])*(lp-lp2);
   y=a*env*((1.f-p[5])*lp+p[5]*lp2+p[4]*.6f*(lp-lp2)+.18f*p[1]*high);break;}
  case 3:{ // displacement release
   float len=(.0007f+.018f*(1.f-p[0]))*(.5f+p[3])*variation;
   float x=t/len;
   if(x<1.f)y=sinf(2*pi*x*(1.f+2.f*p[5]))*sinf(pi*x)*(.6f+.4f*p[1])*(1.f-.5f*p[4]*x);
   break;}
  case 4:{ // rounded mallet impact plus optional damped rebound
   float len=(.00025f+.024f*p[0]*p[0])*(1.15f-.85f*p[1])*(.5f+p[4])*variation;
   float x=t/len;
   if(x<1.f){float s=sinf(pi*x);y=s*s*(.9f+.1f*p[1]*high);}
   float z=(t-len*(1.2f+p[4]))/len;
   if(z>=0&&z<1){float s=sinf(pi*z);y+=.45f*p[3]*s*s;}
   y+=.15f*p[5]*env*sinf(2*pi*phase);break;}
  case 5:{ // independent stick-slip inspired bow, not coupled physical model
   bool hold=gate||t<duration;
   float target=hold?1.f:0.f;
   amp+=(target-amp)*(hold?(.00015f+.003f*(1.f-p[3])):.0007f);
   float edge=.03f+.38f*p[4];
   float slip=phase<edge?1.f-phase/edge:-(phase-edge)/(1.f-edge);
   y=amp*(.3f+.7f*p[1])*(.65f*slip+.2f*lp+.15f*p[5]*diff);break;}
  case 6:{ // asynchronous grains; size and density independent
   clock+=(2.f+198.f*p[3]*p[3])*(1.f+.5f*p[4]*n)*dt;
   if(clock>=1.f){clock-=1.f;grain=1.f;polarity=n<0?-1.f:1.f;grainPhase=0.f;}
   float len=.001f+.12f*p[0]*p[0];
   grainPhase+=dt/len;
   if(grainPhase>=1.f)grain=0;
   float window=grain>0.f?sinf(pi*grainPhase):0.f;
   y=polarity*window*env*((1.f-p[5])*(.6f+.4f*lp)+p[5]*n);break;}
  case 7:{ // Bounce: bounded accelerating sequence with independently decaying impact strength.
   if((fresh||hits>0) && hits<limitHits && (fresh||t>=nextHit) && energy>.001f){
    hitAge=0;impact=!fresh;fresh=false;++hits;
    nextHit=t+fmaxf(.010f,interval*(1.f+.25f*p[7]*n));
    interval=fmaxf(.010f,interval*restitution);
   }
   if(hitAge<hitLength){float x=hitAge/hitLength;float w=4.f*x*(1.f-x);y=energy*w*(.8f+.2f*p[1]*n);}
   if(hitAge<hitLength&&hitAge+dt>=hitLength)energy*=1.f-loss;
   hitAge+=dt;break;}
  case 8:{ // Particles: stochastic impact stream with bounded duration and overlap.
   if((fresh||age<100.f)&&(t<particleDuration||gate)){
    particleClock+=particleRate*(1.f+.85f*p[3]*n)*dt;
    if(fresh||particleClock>=1.f){particleClock=0;hitAge=0;impact=!fresh;fresh=false;energy=.55f+.45f*n*p[7];}
   }
   if(hitAge<hitLength){float x=hitAge/hitLength;float w=4.f*x*(1.f-x);y=energy*w*((1.f-p[5])*lp+p[5]*n);}
   hitAge+=dt;break;}
  case 9:{ // Hybrid: simultaneous bow, blow and strike, shared contour.
   bool hold=gate||t<duration;
   amp+=((hold?1.f:0.f)-amp)*.0008f;
   float flow=.7f+.3f*p[7]*lp;
   float edge=.08f+.25f*(1.f-p[1]);
   float slip=phase<edge?1.f-phase/edge:-(phase-edge)/(1.f-edge);
   float len=.0005f+.020f*(1.f-p[5])*(1.f-p[5]);
   float x=t/len;float strike=x<1.f?4.f*x*(1.f-x)*(.8f+.2f*p[5]*n):0.f;
   y=.5f*(amp*flow*(p[2]*slip+p[3]*lp)+p[4]*strike);break;}
  }
  env*=decay;
  level+=.003f*((mode==9?p[6]:p[2]*p[6])-level);
  return .8f*level*y;
 }
};
