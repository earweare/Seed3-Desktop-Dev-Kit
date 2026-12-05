#include "desktop_devkit.h"
#include "util/CpuLoadMeter.h"
#include "../common/panel.h"
#include <atomic>
using namespace daisy;
static desktop_devkit::Hardware hw;
static float DSY_SDRAM_BSS memory[oli::StorageFloats];
static oli::Engine engine;static oli::Panel panel;
static CpuLoadMeter cpu;static std::atomic<uint32_t> leds{0};static std::atomic<bool> overload{false};
static bool prev[16]{},bypass=false;static float mix=0,gain=0,send=1;
static int cvTarget=0;static const int cvTargets[]={oli::Decay,oli::Absorb,oli::Size,oli::PitchMix,oli::ModDepth,oli::Predelay};
static void Audio(AudioHandle::InputBuffer in,AudioHandle::OutputBuffer out,size_t n){cpu.OnBlockStart();hw.UpdateAllControls();bool b[16],edge[16];float pots[8];for(int i=0;i<16;++i){b[i]=hw.button[i].Pressed();edge[i]=b[i]&&!prev[i];prev[i]=b[i];}for(int i=0;i<8;++i)pots[i]=float(oli::clamp(hw.pot[i].Value(),0,1));
 for(int i=0;i<3;++i)if(edge[i])panel.select(i);if(edge[7]||hw.gate_in[0].Trig())panel.freeze(!panel.frozen);if(edge[8]){panel=oli::Panel{};}if(edge[13])cvTarget=(cvTarget+1)%6;if(edge[14])bypass=!bypass;
 // Gate 2 temporarily holds freeze, without erasing the latch.
 bool g=hw.gate_in[1].State();panel.pots(pots);oli::Params p=panel.params;p.v[oli::Freeze]=(panel.frozen||g)?1:0;
 int k=cvTargets[cvTarget];double cv=hw.cv[1].Value();p.v[k]+=cv*(k==oli::Predelay?500:1);engine.Set(p);
 bool dry=bypass||hw.tog_sw17.Pressed();for(size_t i=0;i<n;++i){mix+=.002f*((dry?0:panel.mix)-mix);send+=.002f*((dry?0.f:1.f)-send);gain+=.002f*(panel.volume*panel.volume-gain);engine.Tick(in[0][i]*send,in[1][i]*send);out[0][i]=gain*((1-mix)*in[0][i]+mix*engine.outL);out[1][i]=gain*((1-mix)*in[1][i]+mix*engine.outR);}
 uint32_t mask=1u<<panel.bank;if(panel.frozen||g)mask|=1u<<7;if(dry)mask|=1u<<14;if(System::GetNow()%1800<100u*(cvTarget+1))mask|=1u<<13;leds.store(mask);cpu.OnBlockEnd();overload.store(cpu.GetMaxCpuLoad()>.8f);}
int main(){hw.Init();hw.seed.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);hw.seed.SetAudioBlockSize(24);for(auto& p:hw.pot)p.SetSampleRate(2000.f);for(auto& c:hw.cv)c.SetSampleRate(2000.f);if(!engine.Init(memory,oli::StorageFloats))while(true){hw.seed.SetLed(true);}cpu.Init(48000,24);hw.seed.StartAudio(Audio);while(true){uint32_t m=leds.load();for(int i=0;i<16;++i)hw.SetLed(i,(m>>i)&1);hw.UpdateLeds();hw.seed.SetLed(overload.load()?System::GetNow()%200<100:System::GetNow()%1000<50);System::Delay(1);}}
