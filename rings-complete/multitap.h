#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
struct Multitap {
 static constexpr int N=480004;
 float *l=nullptr,*r=nullptr;
 int w=0, xf=0, taps=8, oldTaps=8, holdLength=38400;
 bool wasHeld=false;
 float delays[8]{},old[8]{},pan[8]{},oldPan[8]{},phase=0,rate=.5f,depth=0,width=1,fb=.4f,mix=0,freeze=0;
 bool ping=false,reverse=false,oldReverse=false;
 int distribution=0;
 float read(const float* b,float d) const {
  d=fmaxf(2.f,fminf(float(N-3),d));float pos=float(w)-d;if(pos<0)pos+=N;
  int i=int(pos),j=i+1;if(j==N)j=0;float f=pos-i;return b[i]+f*(b[j]-b[i]);
 }
 void Init(float* a,float* b){l=a;r=b;std::fill(l,l+N,0.f);std::fill(r,r+N,0.f);for(int i=0;i<8;i++){delays[i]=old[i]=4800.f*(i+1);pan[i]=oldPan[i]=i%2?1.f:-1.f;}}
 void Control(const float* p,int dist,bool pp,bool rev,float tempo){
  int count=1+int(p[3]*7.999f);float total=(tempo>0?tempo:.001f*powf(10000.f,p[0]))*48000.f;
  float target[8],tp[8];
  for(int i=0;i<8;i++){float u=float(i+1)/count;u=fminf(u,1.f);float exponent=.55f+2.45f*p[2];
   if(dist==1)u=powf(u,exponent);else if(dist==2)u=powf(u,1.f/exponent);else if(dist==3){float jitter=float(((i+1)*137)%97)/97.f-.5f;u=fmaxf(.02f,fminf(1.f,u+jitter*.9f*p[2]/count));}
   else u=powf(u,.75f+.5f*p[2]);
   target[i]=fmaxf(2.f,fminf(float(N-3),total*u));tp[i]=i%2?1.f:-1.f;
  }
  bool change=count!=taps||rev!=reverse;for(int i=0;i<count;i++)if(fabsf(target[i]-delays[i])>fmaxf(8.f,delays[i]*.008f))change=true;
  if(change&&xf==0){for(int i=0;i<8;i++){old[i]=delays[i];oldPan[i]=pan[i];delays[i]=target[i];pan[i]=tp[i];}oldTaps=taps;taps=count;oldReverse=reverse;reverse=rev;xf=960;}
  ping=pp;rate=.02f*powf(250.f,p[4]);depth=p[5]*.002f*48000.f;width=p[6];fb=.97f*p[1];
 }
 void bank(const float* d,const float* pn,int count,bool rev,float &a,float &b){
  a=b=0;for(int i=0;i<count;i++){float off=depth*sinf(6.2831853f*(phase+float(i)/8.f));float delay=d[i]+off;
   float x,y;
   if(rev){ // overlapping reverse grains, read heads move backwards at unit speed
    float window=fmaxf(64.f,d[i]*.48f);
    float q=fmodf(float(w),window)/window;float q2=q+.5f;if(q2>=1)q2-=1;
    float g=.5f-.5f*cosf(6.2831853f*q);
    float d1=delay*.04f+2.f*q*window,d2=delay*.04f+2.f*q2*window;
    x=g*read(l,d1)+(1-g)*read(l,d2);y=g*read(r,d1)+(1-g)*read(r,d2);
   }else{x=read(l,delay);y=read(r,delay);}
   float m=.5f*(x+y),s=.5f*(x-y);float p=pn[i]*width;
   a+=m*(1.f-.65f*p)+s*.5f;b+=m*(1.f+.65f*p)-s*.5f;
  }a/=count;b/=count;
 }
 void Process(float inL,float inR,float targetMix,bool hold,float &outL,float &outR){
  phase+=rate/48000.f;if(phase>=1)phase-=1;
  if(hold&&!wasHeld){holdLength=int(fmaxf(2.f,fminf(float(N-3),delays[taps-1])));}
  wasHeld=hold;
  freeze+=.0008f*((hold?1.f:0.f)-freeze);mix+=.002f*(targetMix-mix);
  float a,b;bank(delays,pan,taps,reverse,a,b);
  if(xf){float x,y;bank(old,oldPan,oldTaps,oldReverse,x,y);float t=1.f-float(xf)/960.f;a=x+(a-x)*t;b=y+(b-y)*t;--xf;}
  float aa=ping?b:a,bb=ping?a:b;
  int capture=w-holdLength;if(capture<0)capture+=N;
  float loopL=l[capture],loopR=r[capture];
  float h=freeze>.9999f?1.f:freeze;
  // Bounded feedback, even for correlated taps and wide pan.
  l[w]=fmaxf(-1.f,fminf(1.f,(1-h)*(inL+fb*aa*.60f)+h*loopL));
  r[w]=fmaxf(-1.f,fminf(1.f,(1-h)*(inR+fb*bb*.60f)+h*loopR));
  if(++w==N)w=0;
  outL=inL+(a-inL)*mix;outR=inR+(b-inR)*mix;
 }
};
