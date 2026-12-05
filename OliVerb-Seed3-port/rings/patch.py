#!/usr/bin/env python3
# Apply only to the exact Rings Complete branch revision supplied in README.
import sys, pathlib, shutil
root=pathlib.Path(sys.argv[1]); main=root/'rings-complete/main.cpp'; s=main.read_text()
def replace(a,b):
 global s
 if s.count(a)!=1: raise RuntimeError(f'Expected exactly one occurrence: {a[:110]} ({s.count(a)})')
 s=s.replace(a,b,1)
replace('#include "multitap.h"','#include "multitap.h"\n#include "oliverb/panel.h"')
replace('static float monitorBuffer[24];','static float monitorBuffer[24];\nstatic oli::Engine oliEngine; static oli::Panel oliPanel;\nstatic float DSY_SDRAM_BSS oliMemory[oli::StorageFloats];\nstatic bool oliPage=false, oliEnabled=false, appliedOli=false; static float oliMix=0;')
# Dedicated page, no collision with current Shift+S10/S11, Shift+S12 clock sync.
replace('if(exciterPage&&edge[15])','if(oliPage&&edge[15]){oliPage=false;suppressShift=true;edge[15]=false;}\n if(!oliPage&&!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[12]){oliPage=true;oliPanel.reset=true;}\n if(exciterPage&&edge[15])')
replace('if(!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[10])','if(!oliPage&&!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[10])')
replace('if(!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[9])','if(!oliPage&&!reverbPage&&!exciterPage&&!suppressShift&&b[15]&&edge[9])')
replace('int pg=exciterPage?4:', 'int pg=oliPage?5:exciterPage?4:')
replace('for(int i=0;i<8;++i){pot[i]=clip(hw.pot[i].Value());int rv=', '''if(page==5){
 for(int i=0;i<8;i++)pot[i]=clip(hw.pot[i].Value());
 for(int i=0;i<3;i++)if(edge[i])oliPanel.select(i);
 if(edge[7])oliPanel.freeze(!oliPanel.frozen);
 if(edge[13])oliEnabled=!oliEnabled;
 if(edge[14])oliPanel.freeze(false);
 oliPanel.pots(pot);
 }else for(int i=0;i<8;++i){pot[i]=clip(hw.pot[i].Value());int rv=''')
# Prevent global S14/S15 logic from intercepting OliVerb controls.
replace('if(edge[13]){if(page==4)', 'if(edge[13]&&page!=5){if(page==4)')
replace('if(edge[14]){if(page==4)', 'if(edge[14]&&page!=5){if(page==4)')
replace('if(appliedModel!=scene.model||appliedPoly!=scene.poly||appliedFx!=scene.fx)changing=true;', 'if(appliedModel!=scene.model||appliedPoly!=scene.poly||appliedFx!=scene.fx||appliedOli!=oliEnabled)changing=true;')
replace('appliedFx=scene.fx;changing=false;', 'appliedFx=scene.fx;appliedOli=oliEnabled;changing=false;')
replace('if(isDelay(appliedFx)){if(appliedModel==6)', '''if(appliedOli){
 if(appliedModel==6){peace.SetDesktopBypass(true);peace.SetExternalOnly(false);peace.SetDesktopEnvelope(s[3],s[4]);strummer.Process(nullptr,24,&state);if(explicitTrigger)state.strum=true;peace.Process(state,patch,input,odd,even,24);}else{strummer.Process(input,24,&state);if(explicitTrigger)state.strum=true;part.SetVoiceMemory(scene.memory!=0);part.Process(state,patch,input,odd,even,24);}
 oliEngine.Set(oliPanel.params);for(size_t i=0;i<count;i++){oliMix+=.002f*(oliPanel.mix-oliMix);float l=odd[i],r=even[i];oliEngine.Tick(l,r);odd[i]=(1-oliMix)*l+oliMix*oliEngine.outL;even[i]=(1-oliMix)*r+oliMix*oliEngine.outR;}
 }else if(isDelay(appliedFx)){if(appliedModel==6)''')
replace('if(sdResult.load()==2&&now%200<100)', 'if(page==5){mask=(1u<<oliPanel.bank)|(1u<<12);if(oliPanel.frozen)mask|=1u<<7;if(oliEnabled)mask|=1u<<13;}if(sdResult.load()==2&&now%200<100)')
replace('delay.Init(delayL,delayR);', 'delay.Init(delayL,delayR);if(!oliEngine.Init(oliMemory,oli::StorageFloats))while(true){hw.seed.SetLed(true);}')
# In Rings, VR8 on page A/C controls original global volume, no independent redundant volume.
replace('oliPanel.pots(pot);','oliPanel.pots(pot);if(oliPanel.bank!=1&&oliPanel.armed[7])scene.p[0][7]=oliPanel.volume;')
# Align pickup baseline with actual volume on each entry.
replace('oliPage=true;oliPanel.reset=true;', 'oliPage=true;oliPanel.volume=scene.p[0][7];oliPanel.reset=true;')
# Build identifiers and output path updated together.
mk=root/'rings-complete/Makefile'; build=root/'rings-complete/build.sh'; old='Rings-Complete-0.3.0'; new='Rings-OliVerb-0.1.0'; m=mk.read_text(); b=build.read_text();assert old in m and old in b
common=main.parent/'oliverb'; common.mkdir(exist_ok=True)
for f in ('oliverb.h','panel.h','LICENSE.txt'):shutil.copy(pathlib.Path(__file__).resolve().parents[1]/'common'/f,common/f)
main.write_text(s);mk.write_text(m.replace(old,new));build.write_text(b.replace(old,new));print('Rings OliVerb patch applied.')
