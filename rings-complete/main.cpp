#include "desktop_devkit.h"
#include "rings/dsp/part.h"
#include "rings/dsp/string_synth_part.h"
#include "rings/dsp/strummer.h"
#include <atomic>
#include <cmath>
#include <cstring>
#include <new>
#include "control.h"
#include "extended.h"
#include "exciter_bank.h"
#include "multitap.h"
#include <cstdio>
#include "util/CpuLoadMeter.h"
using namespace daisy;
static desktop_devkit::Hardware hw;
// Raw storage: no C++ constructors may write SDRAM before hw.Init().
alignas(rings::Part) static unsigned char DSY_SDRAM_BSS partStorage[sizeof(rings::Part)];
alignas(rings::StringSynthPart) static unsigned char DSY_SDRAM_BSS peaceStorage[sizeof(rings::StringSynthPart)];
static rings::Part* partPtr=nullptr;
static rings::StringSynthPart* peacePtr=nullptr;
#define part (*partPtr)
#define peace (*peacePtr)
static rings::Strummer strummer;
static uint16_t DSY_SDRAM_BSS rev1[32768], rev2[32768];
static Multitap delay; static float DSY_SDRAM_BSS delayL[Multitap::N],delayR[Multitap::N];
static float monitorBuffer[24];
static float input[24], odd[24], even[24], fxInput[24], fxL[24], fxR[24];
struct Scene {float p[2][8]; int model, poly, fx, mono; float ext[8]; int exciter, memory, source; float reverb[2][8]; bool editReverb[2]; float delayParams[8]; int distribution; bool ping,reverse; float tempo; float exciters[10][8]; bool classicMix[10]; bool polyBounce; bool clockSync;};
static Scene scene={{{.5f,.5f,.5f,.6f,.5f,.5f,1.f,.7f},{.5f,.5f,.5f,0.f,0.f,.5f,1.f,0.f}},0,1,0,0};
static ExciterBank exc; static bool exciterPage=false, suppressPreset11=false, monitorExciter=false; static float monitorMix=0.f; static Modulator mods[4];
static MidiQueue mq; static MidiState midi; static std::atomic<unsigned> dac1{0},dac2{0};
static float env=0; static float pendingVelocity=1.f; static int cvTarget=0; static bool cvEnabled=true; static float cvZero=0;
static CpuLoadMeter cpu; static std::atomic<bool> overload{false};
struct Saved {Scene scene; int target, channel; bool enabled; float zero;};
static Saved bank[5]; static Saved sdSnapshot; static std::atomic<int> sdRequest{0},sdResult{0}; static bool sdReady=false; static SdmmcHandler sdmmc; static FatFSInterface fs; static FIL file; static bool pickupReset=true; static bool prev[16]={}, armed[8]={}; static float last[8]={}, pickupAnchor[8]={}, pickupValue[8]={};
static uint32_t pressAt[5]={}; static bool stored[5]={}; static int page=0, activeSlot=-1, appliedModel=-1, appliedPoly=-1, appliedFx=-1;
static std::atomic<uint32_t> leds{0}; static float gain=0, wet=0, width=1, fade=1; static bool changing=false; static bool pendingTrigger=false; static float fxBlend=0.f; static bool freezeFx=false; static bool reverbPage=false; static bool suppressPreset10=false; static bool suppressShift=false; static float positionSmooth=.5f;
static float clip(float x){return fmaxf(0.f,fminf(1.f,x));}
static float fineTune(float x){float d=2.f*x-1.f;return fabsf(d)<.025f?0.f:copysignf((fabsf(d)-.025f)/.975f,d);}
static float audioTaper(float x){x=clip(x);return x*x;}
static float mixSmooth[2]{.35f,.35f};
static uint32_t lastTap=0, lastClock=0; static float clockPeriod=0.f; static bool clockSeen=false; static bool isDelay(int fx){return fx==6;}
static bool isReverb(int fx){return fx==2||fx==5;}
static float& effectMix(){return isDelay(scene.fx)?scene.delayParams[7]:isReverb(scene.fx)?scene.reverb[scene.fx==5?1:0][7]:scene.p[1][7];}
static void setEffectMix(float x){effectMix()=clip(x);}
// Physical mapping only; scene storage and MIDI parameter addresses remain unchanged.
static int physicalIndex(int pg,int i){
 // Performance: VR6 output, VR8 input. SHIFT: VR6 global mix, VR8 FX character.
 // EXT: VR5 damping modulation, VR8 modulation smoothing.
 // REVERB: VR6 FX mix, VR8 modulation depth.
 if(pg==0||pg==1){if(i==5)return 7;if(i==7)return 5;}
 if(pg==2){if(i==4)return 7;if(i==7)return 4;}
 if(pg==3){if(i==5)return 7;if(i==7)return 5;}
 return i;
}
static void rebase(){for(auto &a:armed)a=false;pickupReset=true;}
static void Audio(AudioHandle::InputBuffer in,AudioHandle::OutputBuffer out,size_t n){
 cpu.OnBlockStart(); hw.UpdateAllControls(); bool b[16], edge[16]; float pot[8];
 for(int i=0;i<16;++i){b[i]=hw.button[i].Pressed();edge[i]=b[i]&&!prev[i];}
 bool midiTrigger=false; MidiMessage msg; if(mq.overflow.exchange(false))midi.panic();
 while(!midiTrigger && mq.pop(msg)){if(midi.channel && msg.channel!=midi.channel-1)continue;
 if(msg.type==0 && msg.b){midi.on(msg.a,msg.b);midiTrigger=true;}
 else if(msg.type==1 || msg.type==0)midi.release(msg.a);
 else if(msg.type==2)midi.bend=2.f*((int(msg.a)+128*int(msg.b)-8192)/8192.f);
 else if(msg.type==3){if(msg.a==123||msg.a==120)midi.panic();else if(msg.a==64)midi.pedal(msg.b>=64);else if(msg.a>=20&&msg.a<=27){if(msg.a==26)setEffectMix(msg.b/127.f);else scene.p[0][msg.a-20]=msg.b/127.f;rebase();}else if(msg.a==28)scene.model=msg.b*7/128;else if(msg.a==29)scene.poly=1+msg.b*4/128;else if(msg.a==30){scene.fx=msg.b*6/128;freezeFx=false;rebase();}else if(msg.a>=40&&msg.a<=47){if(msg.a==47)scene.p[0][6]=msg.b/127.f;else scene.p[1][msg.a-40]=msg.b/127.f;rebase();}}}
 if(!b[9]){if(!prev[9])suppressPreset10=false;}
 if(!b[10]&&!prev[10])suppressPreset11=false;
 if(!b[15])suppressShift=false;
 if(exciterPage&&edge[15]){exciterPage=false;monitorExciter=false;suppressShift=true;edge[15]=false;}
 if(!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[10]){exciterPage=true;suppressPreset11=true;stored[2]=true;}
 if(reverbPage&&edge[15]){reverbPage=false;suppressShift=true;edge[15]=false;}
 if(!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[9]){reverbPage=true;suppressPreset10=true;stored[1]=true; if(!isDelay(scene.fx)&&scene.fx!=2&&scene.fx!=5){scene.fx=2;freezeFx=false;}}
 int pg=exciterPage?4:reverbPage?3:((b[15]&&!suppressShift)?(b[8]?2:1):0); if(pg!=page){page=pg;rebase();}
 for(int i=0;i<8;++i){pot[i]=clip(hw.pot[i].Value());int rv=scene.fx==5?1:0; int k=physicalIndex(page,i);float &v=page==4?scene.exciters[scene.exciter][i]:page==3?(isDelay(scene.fx)?scene.delayParams[k]:scene.reverb[rv][k]):(page==2?scene.ext[k]:((page==0&&k==6)?effectMix():((page==1&&k==7)?scene.p[0][6]:scene.p[page][k])));if(pickupReset){pickupAnchor[i]=pot[i];pickupValue[i]=v;armed[i]=false;}
 if(!armed[i]&&fabsf(pot[i]-pickupAnchor[i])>(i==7?.025f:.009f))armed[i]=true;
 if(armed[i]&&!(page==2&&k<3)&&!(page==4&&scene.exciter==0)){
  // Relative takeover: the captured physical position maps to the saved value.
  // Both ends remain reachable without crossing the old absolute value.
  float a=pickupAnchor[i],base=pickupValue[i],x=pot[i];
  float target=x>=a?base+(1.f-base)*(x-a)/fmaxf(.001f,1.f-a):base*x/fmaxf(.001f,a);
  // Damping is an absolute performance control after intentional movement;
  // relative pickup can compress its useful range into a few physical degrees.
  if(page==0&&k==3)target=x;
  if(x<=.005f)target=0.f;else if(x>=.995f)target=1.f;
  target=clip(target);
  
  float next=v+.035f*(target-v);
  if(fabsf(target-next)<.0001f)next=target;if(page!=3||isDelay(scene.fx)||isReverb(scene.fx)){if(page==3&&isReverb(scene.fx)&&k<7&&fabsf(next-v)>.001f)scene.editReverb[rv]=true;if(page==3&&isDelay(scene.fx)&&k==0&&fabsf(next-v)>.001f)scene.tempo=0;v=next;}}last[i]=pot[i];}pickupReset=false;
 for(int i=0;i<7;++i)if(edge[i]){if(page==3&&i==0){scene.fx=6;freezeFx=false;rebase();}else if(page==3&&isDelay(scene.fx)&&i==1){uint32_t t=System::GetNow(),dt=t-lastTap;if(lastTap&&dt>=50&&dt<=10000){scene.tempo=dt*.001f;scene.delayParams[0]=clip(log10f(scene.tempo*1000.f)/4.f);rebase();}lastTap=t;}else if(page==3&&isDelay(scene.fx)&&i==3)scene.distribution=(scene.distribution+1)%4;else if(page==3&&isDelay(scene.fx)&&i==4)scene.ping=!scene.ping;else if(page==3&&isDelay(scene.fx)&&i==6)scene.reverse=!scene.reverse;else if(page==4){if(scene.exciter!=i){scene.exciter=i;monitorExciter=false;rebase();}}else if((page==1&&i<6)||(page==3&&(i==2||i==5))){if(scene.fx!=i){freezeFx=false;scene.fx=i;rebase();}}else if(!page)scene.model=i;}
 if(page==3&&edge[7]&&(isDelay(scene.fx)||isReverb(scene.fx))){freezeFx=!freezeFx;if(isReverb(scene.fx))scene.editReverb[scene.fx==5?1:0]=true;}
 if(page==4){for(int j=8;j<=10;j++)if(edge[j]&&!b[15]&&(j!=10||!suppressPreset11)){scene.exciter=j-1;monitorExciter=false;rebase();}}
 if(page==4&&edge[11]&&scene.exciter>0)scene.classicMix[scene.exciter]=!scene.classicMix[scene.exciter];
 if(page==4&&edge[12]&&scene.exciter>0){for(int i=0;i<8;i++)if(i!=2&&i!=6)scene.exciters[scene.exciter][i]=clip(.5f+.4f*exc.noise());rebase();}
 if(edge[13]){if(page==4){if(scene.exciter==7||scene.exciter==8)scene.polyBounce=!scene.polyBounce;else scene.memory=!scene.memory;}else if(page==3){if(isReverb(scene.fx)){scene.editReverb[scene.fx==5?1:0]=!scene.editReverb[scene.fx==5?1:0];freezeFx=false;}}else if(page==2)scene.memory=!scene.memory;else if(page==1)cvEnabled=!cvEnabled;else scene.poly=scene.poly%4+1;}
 if(edge[14]){if(page==4){if(scene.exciter>0)monitorExciter=!monitorExciter;}else if(page==3){freezeFx=false;}else if(page==2)scene.source=(scene.source+1)%6;else if(page==1){cvTarget=(cvTarget+1)%6;if(cvTarget==5){scene.p[1][2]=1.f;rebase();}}else scene.mono=!scene.mono;}
 if(page==1&&edge[11]){scene.clockSync=!scene.clockSync;lastClock=0;clockPeriod=0;clockSeen=false;}
 if(page==1&&edge[6]){cvZero=hw.cv[0].Value();cvEnabled=true;}
 if(page==1&&edge[7]){midi.panic();midi.channel=(midi.channel+1)%17;}
 uint32_t now=System::GetNow();
 for(int i=0;i<5;i++){int j=i+8;if(page>=2|| (i<=3&&b[15])||(i==1&&suppressPreset10)||(i==2&&suppressPreset11)){stored[i]=true;continue;}if(edge[j]){pressAt[i]=now;stored[i]=false;}if(b[j]&&!stored[i]&&now-pressAt[i]>=1000){bank[i]={scene,cvTarget,midi.channel,cvEnabled,cvZero};// Recovery build: RAM presets only; SD initialization intentionally disabled.
stored[i]=true;activeSlot=i;}if(!b[j]&&prev[j]&&!stored[i]){scene=bank[i].scene;lastClock=0;clockPeriod=0;clockSeen=false;freezeFx=false;cvTarget=bank[i].target;cvEnabled=bank[i].enabled;cvZero=bank[i].zero;if(midi.channel!=bank[i].channel)midi.panic();midi.channel=bank[i].channel;activeSlot=i;rebase();}}
 bool gate1=hw.gate_in[0].Trig(),gate2=hw.gate_in[1].Trig();if(scene.clockSync&&gate2){uint32_t t=System::GetNow();uint32_t delta=t-lastClock;if(clockSeen&&delta>=20&&delta<=10000){float measured=delta*.001f;clockPeriod=clockPeriod>0&&fabsf(measured-clockPeriod)<.15f*clockPeriod?.75f*clockPeriod+.25f*measured:measured;}else if(clockSeen)clockPeriod=0.f;lastClock=t;clockSeen=true;}
 bool trigger=((!page||page==4)&&edge[7])||midiTrigger||gate1||(!scene.clockSync&&gate2);for(int i=0;i<16;i++)prev[i]=b[i];
 auto toggle=hw.tog_sw18.Read();bool internal=toggle==Switch3::POS_UP;bool automatic=toggle==Switch3::POS_CENTER;bool left=hw.left_detect.Pressed(),right=hw.right_detect.Pressed();
 bool external=!internal&&(!automatic||left||right);
 auto &p=scene.p[0];auto &s=scene.p[1];
 rings::Patch patch={p[1],p[2],p[3],p[4]};
 float *dest[4]={&patch.structure,&patch.brightness,&patch.damping,&patch.position};for(int i=0;i<4;i++){float m=mods[i].tick(scene.source,scene.ext[3],scene.ext[4],clip(env),midi.velocity);*dest[i]=clip(*dest[i]+m*(2.f*scene.ext[5+i%3]-1.f));}
 float mod=hw.cv[1].Value()*(2.f*s[2]-1.f); float pitchMod=0;
 switch(cvTarget){case 0:patch.structure=clip(patch.structure+mod);break;case 1:patch.brightness=clip(patch.brightness+mod);break;case 2:patch.damping=clip(patch.damping+mod);break;case 3:patch.position=clip(patch.position+mod);break;case 4:pitchMod=12.f*mod;break;}
 // Expand the long-decay region across the physical course. Preserve exact endpoints.
 float d=clip(patch.damping);
 if(scene.model==0)patch.damping=d*(2.f-d);
 else if(scene.model==3||scene.model==6)patch.damping=d;
 else patch.damping=d; 
 positionSmooth += .015f*(patch.position-positionSmooth);patch.position=clip(positionSmooth);
 rings::PerformanceState state{};state.tonic=36.f+60.f*p[0]+fineTune(s[0]);state.note=cvEnabled?cvpitch(hw.cv[0].Value(),cvZero,0.9f+0.2f*s[1]):(midi.active?midi.note-60.f:0.f);state.fm=(cvEnabled?0.f:midi.bend)+pitchMod;state.chord=int(clip(patch.structure)*10.999f);state.velocity=cvTarget==5?clip(1.f-s[2]+s[2]*clip(hw.cv[1].Value())):(midiTrigger?midi.velocity:1.f);state.internal_exciter=!external&&(scene.exciter==0||scene.classicMix[scene.exciter]);state.internal_note=!cvEnabled;state.internal_strum=automatic&&external&&!trigger&&!cvEnabled;
 if(appliedModel!=scene.model||appliedPoly!=scene.poly||appliedFx!=scene.fx)changing=true;
 if(changing&&trigger){pendingTrigger=true;pendingVelocity=state.velocity;trigger=false;}
 const float targetGain=audioTaper(p[7]);
 for(size_t offset=0;offset<n;offset+=24){size_t count=n-offset;if(count>24)count=24;
 if(changing&&fade<=.001f){const bool enteringPeace=scene.model==6&&appliedModel!=6;if(scene.model<6)part.set_model(static_cast<rings::ResonatorModel>(scene.model));if(appliedPoly!=scene.poly){part.set_polyphony(scene.poly);peace.set_polyphony(scene.poly);}if(!isDelay(scene.fx))peace.set_fx(static_cast<rings::FxType>(scene.fx));appliedModel=scene.model;appliedPoly=scene.poly;appliedFx=scene.fx;changing=false;trigger=trigger||pendingTrigger||enteringPeace;if(pendingTrigger)state.velocity=pendingVelocity;pendingTrigger=false;}
 state.strum=trigger; bool explicitTrigger=trigger; if(trigger)state.internal_strum=false; trigger=false;
 for(size_t i=0;i<count;i++){float l=in[0][offset+i],r=in[1][offset+i];input[i]=external?((left&&!right)?l:((right&&!left)?r:.5f*(l+r)))*2.f*p[5]:0.f;}
 const bool listen=page==4&&monitorExciter&&scene.exciter>0;
 const bool custom=scene.exciter>0&&(!external&&appliedModel<6||listen);
 if(custom){float hz=440.f*powf(2.f,(state.tonic+state.note+state.fm-69.f)/12.f);exc.Control(scene.exciter,scene.exciters[scene.exciter],hz);if(explicitTrigger)exc.Trigger();const bool held=midi.count>0||hw.gate_in[0].State()||(!scene.clockSync&&hw.gate_in[1].State())||((!page||page==4)&&b[7]);for(size_t i=0;i<count;i++){float e=exc.Process(held);if(exc.impact&&scene.polyBounce&&!external&&appliedModel<6){explicitTrigger=true;state.strum=true;state.velocity=1.f;}monitorBuffer[i]=e;if(!external&&appliedModel<6)input[i]=e;}}else{for(size_t i=0;i<count;i++)monitorBuffer[i]=0.f;}
 for(size_t i=count;i<24;i++)input[i]=0;
 int rvi=appliedFx==5?1:0;bool rvActive=isReverb(appliedFx)&&scene.editReverb[rvi];float rvParams[8];for(int i=0;i<8;i++)rvParams[i]=scene.reverb[rvi][i];mixSmooth[rvi]+=.04f*(rvParams[7]-mixSmooth[rvi]);rvParams[7]=mixSmooth[rvi];peace.SetDesktopFx(rvParams,rvActive,freezeFx&&rvActive);
 if(isDelay(appliedFx)){if(appliedModel==6){peace.SetDesktopBypass(true);peace.SetExternalOnly(false);peace.SetDesktopEnvelope(s[3],s[4]);strummer.Process(nullptr,24,&state);if(explicitTrigger)state.strum=true;peace.Process(state,patch,input,odd,even,24);}else{strummer.Process(input,24,&state);if(explicitTrigger)state.strum=true;part.SetVoiceMemory(scene.memory!=0);part.Process(state,patch,input,odd,even,24);}const float ratios[9]={.125f,.25f,.333333f,.5f,.666667f,1.f,2.f,3.f,4.f};float syncTime=scene.clockSync&&clockPeriod>0.f?fminf(10.f,clockPeriod*ratios[int(clip(scene.delayParams[0])*8.999f)]):scene.tempo;delay.Control(scene.delayParams,scene.distribution,scene.ping,scene.reverse,syncTime);for(size_t i=0;i<24;i++){float a,b;delay.Process(odd[i],even[i],scene.delayParams[7],freezeFx,a,b);odd[i]=a;even[i]=b;}}else if(appliedModel==6){peace.SetDesktopBypass(false);fxBlend=0.f;peace.SetExternalOnly(false);peace.SetDesktopEnvelope(s[3],s[4]);strummer.Process(nullptr,24,&state);if(explicitTrigger)state.strum=true;peace.Process(state,patch,input,odd,even,24);}else{strummer.Process(input,24,&state);if(explicitTrigger)state.strum=true;part.SetVoiceMemory(scene.memory!=0);part.Process(state,patch,input,odd,even,24);const float extraMix=isReverb(appliedFx)?rvParams[7]:s[7];if(extraMix>0.f||fxBlend>.0001f||freezeFx){peace.SetDesktopBypass(false);peace.SetExternalOnly(true);rings::Patch fxPatch=patch;fxPatch.position=s[5];for(size_t i=0;i<24;i++)fxInput[i]=.5f*(odd[i]+even[i]);peace.Process(state,fxPatch,fxInput,fxL,fxR,24);for(size_t i=0;i<24;i++){fxBlend+=.002f*(extraMix-fxBlend);odd[i]+=(fxL[i]-odd[i])*fxBlend;even[i]+=(-fxR[i]-even[i])*fxBlend;}}else{fxBlend=0.f;}}
 for(size_t i=0;i<count;i++){fade=clip(fade+(changing?-.004f:.004f));gain+=.002f*(targetGain-gain);wet+=.002f*((hw.tog_sw17.Pressed()?0.f:p[6])-wet);width+=.002f*((scene.mono?0.f:s[6])-width);env+=((fabsf(odd[i])+fabsf(even[i]))*.5f-env)*.002f;float mid=.5f*(odd[i]+even[i]),side=.5f*(odd[i]-even[i])*width;monitorMix+=.002f*((listen&&!hw.tog_sw17.Pressed()?1.f:0.f)-monitorMix);float normalL=(1-wet)*in[0][offset+i]+wet*fade*(mid+side),normalR=(1-wet)*in[1][offset+i]+wet*fade*(mid-side);out[0][offset+i]=gain*(normalL+(monitorBuffer[i]-normalL)*monitorMix);out[1][offset+i]=gain*(normalR+(monitorBuffer[i]-normalR)*monitorMix);}
 }
 dac1.store(dac((state.tonic+state.note+state.fm-36.f)/12.f));dac2.store(dac(5.f*env));
 uint32_t mask=1u<<(page==2?scene.exciter:(page==1?scene.fx:scene.model));if(activeSlot>=0)mask|=1u<<(8+activeSlot);if(page)mask|=1u<<15;if(now%1000<100u*scene.poly)mask|=1u<<13;if(scene.mono)mask|=1u<<14;if(page){mask&=~((1u<<13)|(1u<<14));if(cvEnabled)mask|=1u<<13;if(now%1800<100u*(cvTarget+1))mask|=1u<<14;}if(page==1&&scene.clockSync)mask|=1u<<11;if(page==2){mask=(1u<<8)|(1u<<15);if(scene.memory)mask|=1u<<13;if(now%1400<100u*(scene.source+1))mask|=1u<<14;}if(page==4){mask=(1u<<(scene.exciter<7?scene.exciter:scene.exciter+1))|(1u<<15);if(b[7])mask|=1u<<7;if(scene.classicMix[scene.exciter])mask|=1u<<11;if((scene.exciter==7||scene.exciter==8)?scene.polyBounce:scene.memory)mask|=1u<<13;if(monitorExciter)mask|=1u<<14;}if(page==3){mask=(1u<<(isDelay(scene.fx)?0:scene.fx))|(1u<<9);if(isDelay(scene.fx)){if(scene.ping)mask|=1u<<4;if(scene.reverse)mask|=1u<<6;}if(freezeFx)mask|=1u<<7;if(isReverb(scene.fx)&&scene.editReverb[scene.fx==5?1:0])mask|=1u<<13;}if(sdResult.load()==2&&now%200<100)mask|=1u<<12;leds.store(mask);cpu.OnBlockEnd();overload.store(cpu.GetMaxCpuLoad()>.8f);
}
static uint32_t checksum(const Saved& s){const unsigned char* p=reinterpret_cast<const unsigned char*>(&s);uint32_t h=2166136261u;for(size_t i=0;i<sizeof(s);++i)h=(h^p[i])*16777619u;return h;}
struct Record {uint32_t magic; Saved saved; uint32_t check;};
static void loadSD(){SdmmcHandler::Config cfg;cfg.Defaults();cfg.speed=SdmmcHandler::Speed::STANDARD;cfg.width=SdmmcHandler::BusWidth::BITS_4;sdmmc.Init(cfg);fs.Init(FatFSInterface::Config::Media::MEDIA_SD);sdReady=f_mount(&fs.GetSDFileSystem(),"/",1)==FR_OK;if(!sdReady)return;for(int i=0;i<5;i++){char path[20];std::snprintf(path,sizeof(path),"/RNG4P%d.BIN",i+1);Record rec{};UINT n=0;if(f_open(&file,path,FA_READ)==FR_OK){bool ok=f_read(&file,&rec,sizeof(rec),&n)==FR_OK;f_close(&file);if(ok&&n==sizeof(rec)&&rec.magic==0x524e4734&&rec.check==checksum(rec.saved)){auto &s=rec.saved.scene;if(s.model>=0&&s.model<7&&s.poly>=1&&s.poly<=4&&s.fx>=0&&s.fx<7&&s.exciter>=0&&s.exciter<=9&&s.source>=0&&s.source<6&&rec.saved.target>=0&&rec.saved.target<6&&rec.saved.channel>=0&&rec.saved.channel<=16)bank[i]=rec.saved;}}}}
static void saveSD(int i){if(!sdReady){sdResult.store(2);return;}char path[20];std::snprintf(path,sizeof(path),"/RNG4P%d.BIN",i+1);Record rec{0x524e4734,sdSnapshot,checksum(sdSnapshot)};UINT n=0;bool ok=false;if(f_open(&file,path,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK){ok=f_write(&file,&rec,sizeof(rec),&n)==FR_OK&&n==sizeof(rec);if(f_sync(&file)!=FR_OK)ok=false;if(f_close(&file)!=FR_OK)ok=false;}sdResult.store(ok?1:2);}
int main(){hw.Init();hw.seed.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);hw.seed.SetAudioBlockSize(24);for(auto &p:hw.pot)p.SetSampleRate(2000.f);for(auto &c:hw.cv)c.SetSampleRate(2000.f);hw.midi.StartReceive();std::memset(partStorage,0,sizeof(partStorage));std::memset(peaceStorage,0,sizeof(peaceStorage));partPtr=new (partStorage) rings::Part();peacePtr=new (peaceStorage) rings::StringSynthPart();part.Init(rev1);peace.Init(rev2);delay.Init(delayL,delayR);strummer.Init(.01f,2000.f);part.set_polyphony(1);peace.set_polyphony(1);for(int j=0;j<2;j++){float defaults[8]={.65f,.8076923f,j?.40f:.72f,.5f,.571f,1.f,1.f,.35f};for(int i=0;i<8;i++)scene.reverb[j][i]=defaults[i];}{float dp[8]={.65f,.4f,.5f,1.f,.5f,0.f,1.f,.35f};for(int i=0;i<8;i++)scene.delayParams[i]=dp[i];}for(int j=0;j<10;j++){float ep[8]={.3f,.5f,.7f,.25f,.5f,0.f,1.f,0.f};for(int i=0;i<8;i++)scene.exciters[j][i]=ep[i];}{float bp[8]={.6f,.7f,.8f,.7f,.25f,.35f,1.f,.05f};float pp[8]={.45f,.3f,.8f,.7f,.5f,.7f,1.f,.5f};float hp[8]={.6f,.5f,.65f,.35f,.7f,.65f,1.f,.2f};for(int i=0;i<8;i++){scene.exciters[7][i]=bp[i];scene.exciters[8][i]=pp[i];scene.exciters[9][i]=hp[i];}}scene.ext[0]=.3f;scene.ext[1]=.5f;scene.ext[2]=.7f;for(int i=3;i<8;i++)scene.ext[i]=.5f;for(int i=0;i<5;i++){bank[i]={scene,cvTarget,midi.channel,cvEnabled,cvZero};bank[i].scene.model=i;}cpu.Init(48000,24);hw.seed.StartAudio(Audio);while(true){int req=sdRequest.load(std::memory_order_acquire);if(req){saveSD(req-1);sdRequest.store(0,std::memory_order_release);}hw.midi.Listen();while(hw.midi.HasEvents()){auto e=hw.midi.PopEvent();int t=-1;switch(e.type){case NoteOn:t=0;break;case NoteOff:t=1;break;case PitchBend:t=2;break;case ControlChange:t=3;break;default:break;}if(t>=0)mq.push({uint8_t(t),uint8_t(e.channel),e.data[0],e.data[1]});}hw.SetDacOut(DacHandle::Channel::ONE,dac1.load());hw.SetDacOut(DacHandle::Channel::TWO,dac2.load());uint32_t m=leds.load();for(int i=0;i<16;i++)hw.SetLed(i,(m>>i)&1);hw.UpdateLeds();hw.seed.SetLed(overload.load()?System::GetNow()%200<100:System::GetNow()%1000<50);System::Delay(1);}}
