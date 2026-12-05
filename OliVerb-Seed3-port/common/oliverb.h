#pragma once
// Native C++ translation of BOIDSPAT OliVerb 0.3.1 ReferenceOliverb.
// Copyright 2014 Emilie Gillet; Copyright 2015 Matthias Puech. MIT (LICENSE.txt).
// Reference: earweare/BOIDSPAT commit 8f03f907c17dce9854c816d3f221c441c2042ff4, dist/core.js.
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <cstring>
namespace oli {
inline double clamp(double x,double a,double b){return std::max(a,std::min(b,x));}
inline double guard(double x){double a=std::abs(x);if(a<=2)return x;double d=a-2;return std::copysign(2+d/(1+d/2),x);}
constexpr double pi=3.14159265358979323846;
enum Param {Size,Decay,Diffusion,Damping,Absorb,Lush,Drift,ModDepth,ModRate,ModWild,Pitch,PitchMix,Predelay,Freeze,Drive,NumParams};
struct Params {double v[NumParams]={.55,.72,.65,.55,.08,.85,.28,.12,.32,0,0,0,25,0,.5};};
struct Delay {
 float* b=nullptr; int max=0,mask=0,p=0;
 static int capacity(int n){int cap=1;while(cap<n+8)cap*=2;return cap;}
 bool init(int n,float*& mem,size_t& remain){int cap=capacity(n);if(remain<size_t(cap))return false;max=n;mask=cap-1;p=0;b=mem;std::memset(b,0,cap*sizeof(float));mem+=cap;remain-=cap;return true;}
 double read(double d)const{d=clamp(d,2,max);int i=int(d),q=p-i;double t=d-i,a=b[(q+1)&mask],x=b[q&mask],y=b[(q-1)&mask],z=b[(q-2)&mask],c=(y-a)*.5,v=x-y,w=c+v,h=w+v+(z-x)*.5;return ((h*t-(w+h))*t+c)*t+x;}
 void write(double x){b[p]=float(x);} void advance(){p=(p+1)&mask;}
 double ap(double x,double d,double k){double v=read(d),u=x+k*v;write(u);return v-k*u;}
 double fixedAP(double x,int d,double k){double v=b[(p-d)&mask],u=x+k*v;write(u);advance();return v-k*u;}
};
struct RandomOsc {uint32_t seed=1;double a=0,b=0,p=0;bool dir=false;
 double rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return double(seed)/4294967296.;}
 void init(uint32_t s){seed=s;a=p=0;b=2*rnd()-1;dir=b>0;}
 double next(double slope){p+=std::min(1.,slope/std::max(1e-6,std::abs(b-a)));if(p>=1){p-=1;a=b;dir=!dir;double r=.3+.7*rnd();b=a+(dir?1-a:-1-a)*r;}return a+(b-a)*(.5-.5*std::cos(pi*p));}
};
class Engine {
 Delay D[10],pre,P[2],F[4];RandomOsc lfo[8];double nom[10]{},offset[10]{},step[10]{},freezeOffsets[10]{};int T[4]{};bool hasFreeze=false;
 double sr=48000,scale=1.5,phase=.5,lp1=0,lp2=0,hp1=0,hp2=0,freezeK=0,driftPhase=0,alpha=0,sizeAlpha=0,envAlpha=0,relAlpha=0,corrAlpha=0;
 double k=0,freeze=0,lush=0,feedback=0,loss=0,aLP=0,aHP=0,inputGain=0,preSamples=0,ratio=1,mix=0,window=16,energy=0,outputGain=1,corr[2]{},powA[2]{},powB[2]{},pitchNorm[2]{1,1};uint32_t count=0;
 Params params{},smooth{};
 static int maximum(double n,double scale){return int(std::ceil(n*1.35+64*scale));}
 void control(){auto &p=smooth.v;auto &t=params.v;for(int i=0;i<NumParams;++i)p[i]+=(t[i]-p[i])*(i==Size?sizeAlpha:alpha);
  double s=.05+.94*p[Size],f=p[Freeze]>.9999?1:p[Freeze];k=(.3+.5*p[Diffusion])*(1-f)+(hasFreeze?freezeK:.3+.5*p[Diffusion])*f;freeze=f;lush=p[Lush];
  double loop=(nom[4]+nom[5]+nom[6]+nom[7]+nom[8]+nom[9])*s/sr;double rt60=.2*std::pow(300.,p[Decay]),gain=std::exp(-std::log(1000.)*loop/(2*rt60));feedback=(1-f)*(gain+(1.11-gain)*std::pow(clamp((p[Decay]-.9)/.1,0,1),2))+f;
  loss=std::pow(10.,-(1-f)*std::pow(p[Absorb],3.2)*12/20);double lp=(1-f)*(.03+.96*std::min(1.,2*p[Damping]))*std::pow(.13,std::pow(p[Absorb],2))+f,hp=(1-f)*(.001+.12*std::max(0.,2*p[Damping]-1));
  aLP=1-std::pow(1-lp,1/scale);aHP=1-std::pow(1-hp,1/scale);inputGain=(1-f)*.5*std::pow(10.,(p[Drive]-.5)*24/20);preSamples=p[Predelay]*sr*.001;ratio=std::pow(2.,p[Pitch]/12);mix=p[PitchMix]*std::min(1.,std::abs(p[Pitch])*4);window=std::max(16.,std::min(sr*.055,nom[6]*s*.65));
  driftPhase+=16/sr*.071;driftPhase-=std::floor(driftPhase);double drift=1.8*scale*p[Drift]*(1-f),depth=p[ModDepth],wild=p[ModWild],slope=std::pow(p[ModRate],4)*(.000015+.0013*wild)*16/scale;int j=0;
  for(int i=0;i<10;++i){double base=nom[i]*s,target=base;if(i!=5&&i!=8){double excursion=std::min((12+288*wild)*scale*depth,base*(.22+.48*wild)*depth);target+=lfo[j++].next(slope)*excursion;}if(i==6||i==9)target+=drift*std::sin(2*pi*(driftPhase+(i==6?0:.37)));if(hasFreeze)target+=(freezeOffsets[i]-target)*f;target=clamp(target,3,D[i].max-3);if(f==1&&std::abs(target-offset[i])<.02){offset[i]=target;step[i]=0;continue;}step[i]=count==0&&offset[i]==0?0:clamp((target-offset[i])/16,-(.12+.65*wild),.12+.65*wild);if(offset[i]==0)offset[i]=target;}
 }
 double shifted(int i,int ch,double ph,double w1,double w2){double ph2=ph+.5;ph2-=std::floor(ph2);double a=P[ch].read(offset[i]+(ph-.5)*window),b=P[ch].read(offset[i]+(ph2-.5)*window);corr[ch]+=corrAlpha*(a*b-corr[ch]);powA[ch]+=corrAlpha*(a*a-powA[ch]);powB[ch]+=corrAlpha*(b*b-powB[ch]);double rho=clamp(corr[ch]/std::sqrt(powA[ch]*powB[ch]+1e-18),0,1),n=1/std::sqrt(w1*w1+w2*w2+2*rho*w1*w2);pitchNorm[ch]+=.001*(n-pitchNorm[ch]);return (a*w1+b*w2)*pitchNorm[ch];}
public:
 double outL=0,outR=0,protect=0;
 static size_t RequiredFloats(double sr=48000){if(!std::isfinite(sr)||sr<8000||sr>192000)return 0;const int base[10]={113,162,241,399,1253,1738,3411,1513,1363,4782};double scale=sr/32000;size_t n=0;for(int b:base)n+=Delay::capacity(maximum((b-1)*scale,scale));n+=Delay::capacity(int(std::ceil(sr*.5))+4);n+=Delay::capacity(maximum((4782-1)*scale,scale))+Delay::capacity(maximum((3411-1)*scale,scale));for(double t:{.0113,.0239,.0157,.0311})n+=Delay::capacity(int(std::ceil(t*sr))+8);return n;}
 bool Init(float* memory,size_t floats,double sampleRate=48000,uint32_t seed=12345){size_t need=RequiredFloats(sampleRate);if(!memory||!need||floats<need)return false;*this=Engine{};sr=sampleRate;scale=sr/32000;const int base[10]={113,162,241,399,1253,1738,3411,1513,1363,4782};for(int i=0;i<10;++i){nom[i]=(base[i]-1)*scale;if(!D[i].init(maximum(nom[i],scale),memory,floats))return false;}if(!pre.init(int(std::ceil(sr*.5))+4,memory,floats)||!P[0].init(D[9].max,memory,floats)||!P[1].init(D[6].max,memory,floats))return false;for(int i=0;i<8;++i)lfo[i].init(seed+8191*i);const double times[4]={.0113,.0239,.0157,.0311};for(int i=0;i<4;++i){T[i]=int(std::round(times[i]*sr));if(!F[i].init(int(std::ceil(times[i]*sr))+8,memory,floats))return false;}alpha=1-std::exp(-16/(sr*.035));sizeAlpha=1-std::exp(-16/(sr*.08));envAlpha=1-std::exp(-1/(sr*.025));relAlpha=1-std::exp(-1/(sr*.5));corrAlpha=1-std::exp(-1/(sr*.04));control();for(auto& x:step)x=0;return true;}
 void Set(const Params& p){if(std::isfinite(p.v[Freeze])&&p.v[Freeze]>=.5&&params.v[Freeze]<.5){hasFreeze=true;for(int i=0;i<10;++i)freezeOffsets[i]=std::max(3.,std::round(offset[i]));freezeK=k;}for(int i=0;i<NumParams;++i)if(std::isfinite(p.v[i]))params.v[i]=clamp(p.v[i],i==Pitch?-24:0,i==Pitch?24:i==Predelay?500:1);}
 void Tick(double l,double r){if((count++&15)==0)control();for(int i=0;i<10;++i)offset[i]+=step[i];double mono=(l+r)*.5*inputGain,input=preSamples<2?mono:pre.read(preSamples);pre.write(mono);pre.advance();double x=input;for(int i=0;i<4;++i)x=D[i].ap(x,offset[i],k);phase+=(1-ratio)/window;phase-=std::floor(phase);double f1=D[9].read(offset[9]),f2=D[6].read(offset[6]);double level=std::max(std::abs(f1),std::abs(f2));energy+=(level-energy)*(level>energy?envAlpha:relAlpha);double regulation=1/(1+std::max(0.,energy-.40)*.85),fb=feedback*loss*regulation;protect=1-regulation;
  double a=x+fb*f1;lp1+=aLP*(a-lp1);hp1+=aHP*(lp1-hp1);a=guard(lp1-hp1*(1-freeze));a=D[4].ap(a,offset[4],-k);a=D[5].ap(a,offset[5],k);D[6].write(a);double b=x+fb*f2;lp2+=aLP*(b-lp2);hp2+=aHP*(lp2-hp2);b=guard(lp2-hp2*(1-freeze));b=D[7].ap(b,offset[7],k);b=D[8].ap(b,offset[8],-k);D[9].write(b);
  double pl=0,pr=0;if(mix>1e-5){double tri=2*std::min(phase,1-phase),w1=.5-.5*std::cos(pi*tri),w2=1-w1;pl=shifted(9,0,phase,w1,w2);pr=shifted(6,1,phase,w1,w2);double pg=std::min(.76,feedback*loss*.72);P[0].write(guard(b+pg*pr));P[1].write(guard(a+pg*pl));}else{P[0].write(0);P[1].write(0);}P[0].advance();P[1].advance();for(auto& d:D)d.advance();double ol=a+pl*mix*.65,orr=b+pr*mix*.65;double dl=F[1].fixedAP(F[0].fixedAP(ol,T[0],.61),T[1],-.56),dr=F[3].fixedAP(F[2].fixedAP(orr,T[2],.61),T[3],-.56);ol+=(dl-ol)*lush;orr+=(dr-orr)*lush;double ceiling=std::min(1.,.92/std::max(1e-8,std::max(std::abs(ol),std::abs(orr))));outputGain=std::min(ceiling,outputGain+(1-outputGain)*relAlpha);protect=std::max(protect,1-outputGain);outL=ol*outputGain;outR=orr*outputGain;}
};
} // namespace oli
