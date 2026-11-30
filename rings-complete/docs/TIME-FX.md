# TIME FX — RINGS COMPLETE 0.3.0
Access: hold S16 and press S10, then release both. S16 exits.
S1 Multitap; S3 Reverb I; S6 Reverb II. All seven synthesis engines supported.
| Pot | Delay | Reverb |
|---|---|---|
| VR1 | 1 ms–10 s, exponential | Decay |
| VR2 | Feedback | Diffusion |
| VR3 | Distribution shape | Absorption |
| VR4 | 1–8 taps | Injection |
| VR5 | Mod rate 0.02–5 Hz | Mod rate |
| VR6 | FX mix | FX mix |
| VR7 | Width | Width |
| VR8 | Mod depth 0–2 ms | Mod depth |
S2 tap tempo (50 ms–10 s), S4 distribution cycle, S5 ping-pong, S7 reverse, S8 freeze, S15 unfreeze. S14 original/custom reverb only. Performance VR7 and MIDI CC26 share current FX mix. Performance VR6 output, VR8 input.
Delay uses two 480004-sample float SDRAM rings, 48 kHz. Time and tap-count changes crossfade over 20 ms. Freeze recirculates an integer-length stereo loop at unity after transition; physical verification pending. Distribution and reverse remain available while frozen. No MIDI clock sync. Presets RAM only, SD disabled. Last successful initial Multitap build: https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/46423935597. Freeze update 0a2dfb9 requires fresh build and hardware tests.
