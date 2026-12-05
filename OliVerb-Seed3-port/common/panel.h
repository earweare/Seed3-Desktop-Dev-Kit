#pragma once
#include "oliverb.h"
namespace oli {
constexpr size_t StorageFloats=107520; // RequiredFloats(48000)
struct Panel {
 Params params{};float mix=.35f,volume=.7f;int bank=0;bool frozen=false;float anchor[8]{},initial[8]{};bool armed[8]{},reset=true;
 // A: musical space. B: modulation and pitch. VR6 always mix, VR8 output on standalone.
 int index(int i)const{static const int map[3][8]={{Size,Decay,Damping,Absorb,Diffusion,-1,Lush,-2},{Predelay,Drift,ModDepth,ModRate,ModWild,-1,PitchMix,Pitch},{Drive,Decay,Absorb,Predelay,Pitch,-1,PitchMix,-2}};return map[bank][i];}
 float normalized(int i)const{int k=index(i);if(k==-1)return mix;if(k==-2)return volume;if(k==Pitch)return float((params.v[k]+24)/48);if(k==Predelay)return float(params.v[k]/500);return float(params.v[k]);}
 void set(int i,float v){v=float(clamp(v,0,1));int k=index(i);if(k==-1)mix=v;else if(k==-2)volume=v;else params.v[k]=k==Pitch?48*v-24:k==Predelay?500*v:v;}
 void select(int b){if(bank!=b){bank=b;reset=true;}}
 void pots(const float p[8]){for(int i=0;i<8;++i){if(reset){anchor[i]=p[i];initial[i]=normalized(i);armed[i]=false;}if(!armed[i]&&std::abs(p[i]-anchor[i])>.012f)armed[i]=true;if(armed[i]){float a=anchor[i],b=initial[i],x=p[i];float t=x>=a?b+(1-b)*(x-a)/std::max(.001f,1-a):b*x/std::max(.001f,a);if(x<=.005f)t=0;if(x>=.995f)t=1;set(i,normalized(i)+.08f*(t-normalized(i)));}}reset=false;}
 void freeze(bool f){frozen=f;params.v[Freeze]=f?1:0;}
};
}
