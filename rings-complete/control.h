#pragma once
#include <cstdint>
#include <cmath>
#include <atomic>
struct MidiMessage { uint8_t type, channel, a, b; };
struct MidiQueue {
 MidiMessage data[128]{}; std::atomic<unsigned> write{0}, read{0}; std::atomic<bool> overflow{false};
 bool push(MidiMessage m){unsigned w=write.load(std::memory_order_relaxed), n=(w+1)%128;if(n==read.load(std::memory_order_acquire)){overflow.store(true);return false;}data[w]=m;write.store(n,std::memory_order_release);return true;}
 bool pop(MidiMessage &m){unsigned r=read.load(std::memory_order_relaxed);if(r==write.load(std::memory_order_acquire))return false;m=data[r];read.store((r+1)%128,std::memory_order_release);return true;}
};
struct MidiState {
 int note=60, channel=0; bool active=false; float velocity=1, bend=0; bool held[128]{};
 uint8_t order[128]{}; unsigned count=0;
 void off(unsigned n){if(n>=128)return;held[n]=false;for(unsigned i=0;i<count;i++)if(order[i]==n){for(unsigned j=i+1;j<count;j++)order[j-1]=order[j];--count;break;}}
 void on(unsigned n,unsigned v){if(n>=128)return;off(n);held[n]=true;order[count++]=n;note=n;velocity=v/127.f;active=true;}
 void release(unsigned n){off(n);if(count)note=order[count-1];}
 void panic(){count=0;for(auto &h:held)h=false;bend=0;}
};
inline float unit(float x){return fmaxf(0.f,fminf(1.f,x));}
inline float cvpitch(float raw,float zero,float scale){return (raw-zero)*60.f*scale;}
inline unsigned dac(float v){return unsigned(unit(v/5.f)*4095.f+.5f);}
