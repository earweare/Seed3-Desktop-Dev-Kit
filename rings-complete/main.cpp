#include "desktop_devkit.h"
#include "rings/dsp/part.h"
#include "rings/dsp/string_synth_part.h"
#include "rings/dsp/strummer.h"
#include <atomic>
#include <cmath>
#include <cstring>
#include <new>
#include "control.h"
#include "util/CpuLoadMeter.h"
using namespace daisy;
static desktop_devkit::Hardware hw;
static rings::Part DSY_SDRAM_BSS part;
static rings::StringSynthPart DSY_SDRAM_BSS peace;
static rings::Strummer strummer;
static uint16_t DSY_SDRAM_BSS rev1[32768], rev2[32768];
static float input[24], odd[24], even[24], fxInput[24], fxL[24], fxR[24];
struct Scene {float p[2][8]; int model, poly, fx, mono;};
static Scene scene={{{.5f,.5f,.5f,.6f,.5f,.5f,1.f,.7f},{.5f,.5f,.5f,0.f,0.f,.5f,1.f,0.f}},0,1,0,0};
static MidiQueue mq; static MidiState midi; static std::atomic<unsigned> dac1{0},dac2{0};
static float env=0, velocityGain=1; static int cvTarget=0; static bool cvEnabled=false; static float cvZero=0;
static CpuLoadMeter cpu; static std::atomic<bool> overload{false};
struct Saved {Scene scene; int target, channel; bool enabled; float zero;};
static Saved bank[5]; static bool pickupReset=true; static bool prev[16]={}, armed[8]={}; static float last[8]={};
static uint32_t pressAt[5]={}; static bool stored[5]={}; static int page=0, activeSlot=-1, appliedModel=-1, appliedPoly=-1, appliedFx=-1;
static std::atomic<uint32_t> leds{0}; static float gain=0, wet=0, width=1, fade=1; static bool changing=false; static bool pendingTrigger=false; static float fxBlend=0.f;
static float clip(float x){return fmaxf(0.f,fminf(1.f,x));}
static float fineTune(float x){float d=2.f*x-1.f;return fabsf(d)<.025f?0.f:copysignf((fabsf(d)-.025f)/.975f,d);}
static float audioTaper(float x){x=clip(x);return (powf(10.f,3.f*x)-1.f)/999.f;}
static void rebase(){for(auto &a:armed)a=false;pickupReset=true;}
static void Audio(AudioHandle::InputBuffer in,AudioHandle::OutputBuffer out,size_t n){
 cpu.OnBlockStart(); hw.UpdateAllControls(); bool b[16], edge[16]; float pot[8];
 for(int i=0;i<16;++i){b[i]=hw.button[i].Pressed();edge[i]=b[i]&&!prev[i];}
 bool midiTrigger=false; MidiMessage msg; if(mq.overflow.exchange(false))midi.panic();
 while(!midiTrigger && mq.pop(msg)){if(midi.channel && msg.channel!=midi.channel-1)continue;
 if(msg.type==0 && msg.b){midi.on(msg.a,msg.b);midiTrigger=true;}
 else if(msg.type==1 || msg.type==0)midi.release(msg.a);
 else if(msg.type==2)midi.bend=2.f*((int(msg.a)+128*int(msg.b)-8192)/8192.f);
 else if(msg.type==3){if(msg.a==123||msg.a==120)midi.panic();else if(msg.a==64)midi.pedal(msg.b>=64);else if(msg.a>=20&&msg.a<=27){scene.p[0][msg.a-20]=msg.b/127.f;rebase();}else if(msg.a==28)scene.model=msg.b*7/128;else if(msg.a==29)scene.poly=1+msg.b*4/128;else if(msg.a==30)scene.fx=msg.b*6/128;else if(msg.a>=40&&msg.a<=47){scene.p[1][msg.a-40]=msg.b/127.f;rebase();}}}
 int pg=b[15]?1:0; if(pg!=page){page=pg;rebase();}
 for(int i=0;i<8;++i){pot[i]=clip(hw.pot[i].Value());float &v=scene.p[page][i];if(fabsf(pot[i]-v)<.025f||(!pickupReset&&(last[i]-v)*(pot[i]-v)<=0))armed[i]=true;if(armed[i])v=pot[i]<.005f?0.f:(pot[i]>.995f?1.f:pot[i]);last[i]=pot[i];}pickupReset=false;
 for(int i=0;i<7;++i)if(edge[i]){if(page&&i<6)scene.fx=i;else if(!page)scene.model=i;}
 if(edge[13]){if(page)cvEnabled=!cvEnabled;else scene.poly=scene.poly%4+1;}
 if(edge[14]){if(page)cvTarget=(cvTarget+1)%5;else scene.mono=!scene.mono;}
 if(page&&edge[6])cvZero=hw.cv[0].Value();
 if(page&&edge[7]){midi.panic();midi.channel=(midi.channel+1)%17;}
 uint32_t now=System::GetNow();
 for(int i=0;i<5;i++){int j=i+8;if(edge[j]){pressAt[i]=now;stored[i]=false;}if(b[j]&&!stored[i]&&now-pressAt[i]>=1000){bank[i]={scene,cvTarget,midi.channel,cvEnabled,cvZero};stored[i]=true;activeSlot=i;}if(!b[j]&&prev[j]&&!stored[i]){scene=bank[i].scene;cvTarget=bank[i].target;cvEnabled=bank[i].enabled;cvZero=bank[i].zero;if(midi.channel!=bank[i].channel)midi.panic();midi.channel=bank[i].channel;activeSlot=i;rebase();}}
 bool gate1=hw.gate_in[0].Trig(),gate2=hw.gate_in[1].Trig();bool trigger=(!page&&edge[7])||midiTrigger||gate1||gate2;for(int i=0;i<16;i++)prev[i]=b[i];
 auto toggle=hw.tog_sw18.Read();bool internal=toggle==Switch3::POS_UP;bool automatic=toggle==Switch3::POS_CENTER;bool left=hw.left_detect.Pressed(),right=hw.right_detect.Pressed();
 bool external=!internal&&(!automatic||left||right);
 auto &p=scene.p[0];auto &s=scene.p[1];
 rings::Patch patch={p[1],p[2],p[3],p[4]};
 float mod=hw.cv[1].Value()*(2.f*s[2]-1.f); float pitchMod=0;
 switch(cvTarget){case 0:patch.structure=clip(patch.structure+mod);break;case 1:patch.brightness=clip(patch.brightness+mod);break;case 2:patch.damping=clip(patch.damping+mod);break;case 3:patch.position=clip(patch.position+mod);break;case 4:pitchMod=12.f*mod;break;}
 rings::PerformanceState state{};state.tonic=36.f+60.f*p[0]+fineTune(s[0]);state.note=(midi.active?midi.note-60.f:0.f)+(cvEnabled?cvpitch(hw.cv[0].Value(),cvZero,0.9f+0.2f*s[1]):0.f);state.fm=midi.bend+pitchMod;state.chord=int(clip(patch.structure)*10.999f);state.internal_exciter=!external;state.internal_note=true;state.internal_strum=automatic&&external&&!trigger;
 if(appliedModel!=scene.model||appliedPoly!=scene.poly||appliedFx!=scene.fx)changing=true;
 if(changing&&trigger){pendingTrigger=true;trigger=false;}
 const float targetGain=audioTaper(p[7]);
 for(size_t offset=0;offset<n;offset+=24){size_t count=n-offset;if(count>24)count=24;
 if(changing&&fade<=.001f){const bool enteringPeace=scene.model==6&&appliedModel!=6;if(scene.model<6)part.set_model(static_cast<rings::ResonatorModel>(scene.model));part.set_polyphony(scene.poly);peace.set_polyphony(scene.poly);peace.set_fx(static_cast<rings::FxType>(scene.fx));appliedModel=scene.model;appliedPoly=scene.poly;appliedFx=scene.fx;changing=false;trigger=trigger||pendingTrigger||enteringPeace;pendingTrigger=false;}
 state.strum=trigger; const bool explicitTrigger=trigger; if(trigger)state.internal_strum=false; trigger=false;
 for(size_t i=0;i<count;i++){float l=in[0][offset+i],r=in[1][offset+i];input[i]=external?((left&&!right)?l:((right&&!left)?r:.5f*(l+r)))*2.f*p[5]:0.f;}
 for(size_t i=count;i<24;i++)input[i]=0;
 if(appliedModel==6){fxBlend=0.f;peace.SetExternalOnly(false);peace.SetDesktopEnvelope(s[3],s[4]);strummer.Process(nullptr,24,&state);if(explicitTrigger)state.strum=true;peace.Process(state,patch,input,odd,even,24);}else{strummer.Process(input,24,&state);if(explicitTrigger)state.strum=true;part.Process(state,patch,input,odd,even,24);if(s[7]>0.f||fxBlend>.0001f){peace.SetExternalOnly(true);rings::Patch fxPatch=patch;fxPatch.position=s[5];for(size_t i=0;i<24;i++)fxInput[i]=.5f*(odd[i]+even[i]);peace.Process(state,fxPatch,fxInput,fxL,fxR,24);for(size_t i=0;i<24;i++){fxBlend+=.002f*(s[7]-fxBlend);odd[i]+=(fxL[i]-odd[i])*fxBlend;even[i]+=(-fxR[i]-even[i])*fxBlend;}}else{fxBlend=0.f;}}
 for(size_t i=0;i<count;i++){fade=clip(fade+(changing?-.004f:.004f));gain+=.002f*(targetGain-gain);wet+=.002f*((hw.tog_sw17.Pressed()?0.f:p[6])-wet);width+=.002f*((scene.mono?0.f:s[6])-width);env+=((fabsf(odd[i])+fabsf(even[i]))*.5f-env)*.002f;velocityGain+=.002f*((midi.active?midi.velocity:1.f)-velocityGain);float mid=.5f*(odd[i]+even[i]),side=.5f*(odd[i]-even[i])*width;out[0][offset+i]=gain*((1-wet)*in[0][offset+i]+wet*fade*velocityGain*(mid+side));out[1][offset+i]=gain*((1-wet)*in[1][offset+i]+wet*fade*velocityGain*(mid-side));}
 }
 dac1.store(dac((state.tonic+state.note+state.fm-36.f)/12.f));dac2.store(dac(5.f*env));
 uint32_t mask=1u<<(page?scene.fx:scene.model);if(activeSlot>=0)mask|=1u<<(8+activeSlot);if(page)mask|=1u<<15;if(now%1000<100u*scene.poly)mask|=1u<<13;if(scene.mono)mask|=1u<<14;if(page){mask&=~((1u<<13)|(1u<<14));if(cvEnabled)mask|=1u<<13;if(now%1200<100u*(cvTarget+1))mask|=1u<<14;}leds.store(mask);cpu.OnBlockEnd();overload.store(cpu.GetMaxCpuLoad()>.8f);
}
int main(){hw.Init();hw.seed.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);hw.seed.SetAudioBlockSize(24);for(auto &p:hw.pot)p.SetSampleRate(2000.f);for(auto &c:hw.cv)c.SetSampleRate(2000.f);hw.midi.StartReceive();std::memset(static_cast<void*>(&part),0,sizeof(part));std::memset(static_cast<void*>(&peace),0,sizeof(peace));new (&part) rings::Part();new (&peace) rings::StringSynthPart();part.Init(rev1);peace.Init(rev2);strummer.Init(.01f,2000.f);part.set_polyphony(1);peace.set_polyphony(1);for(int i=0;i<5;i++){bank[i]={scene,cvTarget,midi.channel,cvEnabled,cvZero};bank[i].scene.model=i;}cpu.Init(48000,24);hw.seed.StartAudio(Audio);while(true){hw.midi.Listen();while(hw.midi.HasEvents()){auto e=hw.midi.PopEvent();int t=-1;switch(e.type){case NoteOn:t=0;break;case NoteOff:t=1;break;case PitchBend:t=2;break;case ControlChange:t=3;break;default:break;}if(t>=0)mq.push({uint8_t(t),uint8_t(e.channel),e.data[0],e.data[1]});}hw.SetDacOut(DacHandle::Channel::ONE,dac1.load());hw.SetDacOut(DacHandle::Channel::TWO,dac2.load());uint32_t m=leds.load();for(int i=0;i<16;i++)hw.SetLed(i,(m>>i)&1);hw.UpdateLeds();hw.seed.SetLed(overload.load()?System::GetNow()%200<100:System::GetNow()%1000<50);System::Delay(1);}}
