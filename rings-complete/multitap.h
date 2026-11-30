#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
struct Multitap {
 static constexpr int N=480004;
 float *l=nullptr,*r=nullptr;
 int w=0, xf=0, xfLength=4800, taps=8, oldTaps=8, holdLength=38400;
 bool wasHeld=false;
 float delays[8]{},old[8]{},pan[8]{},oldPan[8]{},phase=0,rate=.5f,depth=0,width=1,fb=.4f,mix=0,freeze=0;
 bool ping=false,reverse=false,oldReverse=false;
 int distribution=0;
 float cached[8]{}; float stableTime=0.f,stableShape=0.f,stableCount=0.f; bool controlsReady=false; float cachedTempo=-1.f; int cachedDist=-1; bool cachedReverse=false; bool configured=false;
 float modOffset[8]{},modStep[8]{},reversePhase[8]{},oldReversePhase[8]{};
 float smoothDepth=0.f,smoothWidth=1.f,smoothFb=.4f,pingBlend=0.f;
 float read(const float* b,float d) const {
  d=fmaxf(2.f,fminf(float(N-3),d));int whole=int(d);float f=d-whole;int i=w-whole;if(i<0)i+=N;int j=i?i-1:N-1;if(f==0.f)return b[i];
  // Cubic interpolation preserves more high frequency detail on modulated reads.
  int k=i+1;if(k==N)k=0;int m=j?j-1:N-1;
  float y0=b[k],y1=b[i],y2=b[j],y3=b[m];
  float c1=.5f*(y2-y0),c2=y0-2.5f*y1+2.f*y2-.5f*y3,c3=.5f*(y3-y0)+1.5f*(y1-y2);
  return ((c3*f+c2)*f+c1)*f+y1;
 }
 void Init(float* a,float* b){l=a;r=b;std::fill(l,l+N,0.f);std::fill(r,r+N,0.f);for(int i=0;i<8;i++){delays[i]=old[i]=4800.f*(i+1);pan[i]=oldPan[i]=i%2?1.f:-1.f;}}
 void Control(const float* p,int dist,bool pp,bool rev,float tempo){
  // Hysteresis on timing controls prevents stationary ADC noise from retriggering fades.
  if(!controlsReady){stableTime=p[0];stableShape=p[2];stableCount=p[3];controlsReady=true;}
  if(fabsf(p[0]-stableTime)>.012f)stableTime=p[0];
  if(fabsf(p[2]-stableShape)>.012f)stableShape=p[2];
  if(fabsf(p[3]-stableCount)>.035f)stableCount=p[3];
  float v[8];for(int i=0;i<8;i++)v[i]=p[i];v[0]=stableTime;v[2]=stableShape;v[3]=stableCount;p=v;
  bool update=!configured||dist!=cachedDist||rev!=cachedReverse||tempo!=cachedTempo;
  for(int i=0;i<8;i++)if(fabsf(p[i]-cached[i])>(i==3?.025f:.006f))update=true;
  if(update&&xf==0){
  const bool first=!configured;
  for(int i=0;i<8;i++)cached[i]=p[i];cachedTempo=tempo;cachedDist=dist;cachedReverse=rev;configured=true;
  int count=1+int(p[3]*7.999f);float total=(tempo>0?tempo:.001f*powf(10000.f,p[0]))*48000.f;
  float target[8],tp[8];
  for(int i=0;i<8;i++){float u=float(i+1)/count;u=fminf(u,1.f);float exponent=.55f+2.45f*p[2];
   if(dist==1)u=powf(u,exponent);else if(dist==2)u=powf(u,1.f/exponent);else if(dist==3){float jitter=float(((i+1)*137)%97)/97.f-.5f;u=fmaxf(.02f,fminf(1.f,u+jitter*.9f*p[2]/count));}
   else u=powf(u,.75f+.5f*p[2]);
   target[i]=floorf(fmaxf(2.f,fminf(float(N-3),total*u))+.5f);tp[i]=i%2?1.f:-1.f;
  }
  bool change=count!=taps||rev!=reverse;for(int i=0;i<count;i++)if(fabsf(target[i]-delays[i])>fmaxf(8.f,delays[i]*.008f))change=true;
  if(change||first){
   float displacement=0.f;for(int i=0;i<count;i++)displacement=fmaxf(displacement,fabsf(target[i]-delays[i]));
   // 60–180 ms smooth transition; only two banks active at once.
   xfLength=2880+int(5760.f*fminf(1.f,displacement/24000.f));
   for(int i=0;i<8;i++){old[i]=delays[i];oldPan[i]=pan[i];oldReversePhase[i]=reversePhase[i];delays[i]=target[i];pan[i]=tp[i];}
   oldTaps=taps;taps=count;oldReverse=reverse;reverse=rev;xf=first?0:xfLength;
  }
  rate=.02f*powf(250.f,p[4]);depth=p[5]*.002f*48000.f;width=p[6];fb=.97f*p[1];
  }
  ping=pp;
  smoothDepth+=.025f*(depth-smoothDepth);
  if(depth==0.f&&smoothDepth<.0001f){smoothDepth=0.f;for(int i=0;i<8;i++){modStep[i]=-modOffset[i]/24.f;}}else for(int i=0;i<8;i++){float target=smoothDepth*sinf(6.2831853f*(phase+rate*24.f/48000.f+float(i)/8.f));modStep[i]=(target-modOffset[i])/24.f;}
 }
 void bank(const float* d,const float* pn,int count,bool rev,float* rp,float &a,float &b,float &returnL,float &returnR){
  a=b=0;returnL=returnR=0;for(int i=0;i<count;i++){float delay=d[i]+modOffset[i];
   float x,y;
   if(rev){ // overlapping reverse grains, read heads move backwards at unit speed
    float window=fmaxf(64.f,d[i]*.48f);
    float q=rp[i];rp[i]+=1.f/window;if(rp[i]>=1.f)rp[i]-=1.f;
    float q2=q+.5f;if(q2>=1)q2-=1;
    float u=q<.5f?2.f*q:2.f*(1.f-q);float g=u*u*(3.f-2.f*u);
    float d1=delay*.04f+2.f*q*window,d2=delay*.04f+2.f*q2*window;
    x=g*read(l,d1)+(1-g)*read(l,d2);y=g*read(r,d1)+(1-g)*read(r,d2);
   }else{x=read(l,delay);y=read(r,delay);}
   // Balance each stereo tap without collapsing the input to mono or cancelling opposite polarity pickups.
   float p=pn[i]*smoothWidth;
   a+=x*(1.f-.45f*p);b+=y*(1.f+.45f*p);
   returnL+=x;returnR+=y;
  }
  // Energy-normalized wet output: isolated echoes are louder than with 1/N.
  // Feedback retains a separate bounded average, independent of wet gain.
  const float wetNorm=1.f/sqrtf(float(count));a*=wetNorm;b*=wetNorm;
  returnL/=count;returnR/=count;
 }
 static float limit(float x){float a=fabsf(x);if(a<=.75f)return x;float d=a-.75f;return copysignf(.75f+.25f*d/(.25f+d),x);}
 void Process(float inL,float inR,float targetMix,bool hold,float &outL,float &outR){
  phase+=rate/48000.f;if(phase>=1)phase-=1;
  for(int i=0;i<8;i++)modOffset[i]+=modStep[i];
  smoothWidth+=.002f*(width-smoothWidth);smoothFb+=.002f*(fb-smoothFb);pingBlend+=.002f*((ping?1.f:0.f)-pingBlend);
  if(hold&&!wasHeld){holdLength=int(fmaxf(2.f,fminf(float(N-3),delays[taps-1])));}
  wasHeld=hold;
  freeze+=.0008f*((hold?1.f:0.f)-freeze);mix+=.002f*(targetMix-mix);
  float a,b,retL,retR;bank(delays,pan,taps,reverse,reversePhase,a,b,retL,retR);
  if(xf){float x,y,rl,rr;bank(old,oldPan,oldTaps,oldReverse,oldReversePhase,x,y,rl,rr);float t=1.f-float(xf-1)/float(xfLength-1);t=t*t*t*(10.f+t*(-15.f+6.f*t));a=x+(a-x)*t;b=y+(b-y)*t;retL=rl+(retL-rl)*t;retR=rr+(retR-rr)*t;--xf;}
  float aa=retL+(retR-retL)*pingBlend,bb=retR+(retL-retR)*pingBlend;
  int capture=w-holdLength;if(capture<0)capture+=N;
  float loopL=l[capture],loopR=r[capture];
  float h=freeze>.9999f?1.f:freeze;
  // Bounded feedback, even for correlated taps and wide pan.
  l[w]=(1-h)*limit(inL+smoothFb*aa*.92f)+h*loopL;
  r[w]=(1-h)*limit(inR+smoothFb*bb*.92f)+h*loopR;
  if(++w==N)w=0;
  outL=inL+(a-inL)*mix;outR=inR+(b-inR)*mix;
 }
};
