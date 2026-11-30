from pathlib import Path
root=Path("deps/eurorack/rings/dsp")
def edit(path, pairs):
    p=root/path
    s=p.read_text()
    for a,b in pairs:
        assert s.count(a)==1, (path,a,s.count(a))
        s=s.replace(a,b)
    p.write_text(s)
edit("string_synth_part.h", [
 ("  inline void set_fx(FxType fx_type) {", """  // Desktop extension: independent AD envelope and effects-only routing.
  void SetDesktopEnvelope(float attack, float drone) {
    desktop_attack_ = attack;
    desktop_drone_ = drone;
  }
  void SetExternalOnly(bool enabled) { external_only_ = enabled; }
  inline void set_fx(FxType fx_type) {"""),
 ("  bool clear_fx_;", """  bool clear_fx_;
  bool external_only_ = false;
  float desktop_attack_ = 0.0f;
  float desktop_drone_ = 0.0f;
  float drone_smoothed_ = 0.0f;""")
])
edit("string_synth_part.cc", [
 ("""  float decay = shape;
  float attack = 0.0f;
  if (shape < 0.5f) {
    attack = 0.0f;
  } else {
    attack = (shape - 0.5f) * 2.0f;
  }""", """  float decay = shape;
  float attack = desktop_attack_;
  drone_smoothed_ += 0.01f * (desktop_drone_ - drone_smoothed_);"""),
 ("""    float drone = shape < 0.98f ? 0.0f : (shape - 0.98f) * 55.0f;
    if (drone >= 1.0f) drone = 1.0f;""", """    float drone = drone_smoothed_;"""),
 ("""  // Assign note to a voice.
  uint8_t envelope_flags""", """  if (!external_only_) {
  // Assign note to a voice.
  uint8_t envelope_flags"""),
 ("""  if (clear_fx_) {""", """  } else {
    copy(&in[0], &in[size], &aux[0]);
    copy(&in[0], &in[size], &out[0]);
  }
  if (clear_fx_) {""")
])

edit("part.h", [
 ("  inline bool bypass() const", """  void SetVoiceMemory(bool enabled) { voice_memory_ = enabled; }
  inline bool bypass() const"""),
 ("  bool bypass_;", """  bool voice_memory_ = false;
  Patch voice_patch_[4]{};
  bool voice_valid_[4]{};
  bool bypass_;"""),
 ("    dirty_ = true;\n  }\n  \n  inline ResonatorModel", """    if (active_voice_ >= polyphony_) active_voice_ = 0;
    for (int32_t i = old_polyphony; i < polyphony_; ++i) voice_valid_[i] = false;
    dirty_ = true;
  }
  
  inline ResonatorModel""")
])
edit("part.cc", [
 ("  note_[active_voice_] = note_filter_.note();", """  note_[active_voice_] = note_filter_.note();
  if (performance_state.strum || !voice_valid_[active_voice_]) {
    voice_patch_[active_voice_] = patch;
    voice_valid_[active_voice_] = true;
  }"""),
 ("    float cutoff = patch.brightness * (2.0f - patch.brightness);", """    const Patch& vp = voice_memory_ && voice_valid_[voice] ? voice_patch_[voice] : patch;
    float cutoff = vp.brightness * (2.0f - vp.brightness);"""),
])
p=root/"part.cc"
s=p.read_text()
a="voice, performance_state, patch, frequency, filter_cutoff, size);"
assert s.count(a)==3
p.write_text(s.replace(a,"voice, performance_state, vp, frequency, filter_cutoff, size);"))

edit("fx/reverb.h", [
 ("    const float kap = diffusion_;", """    const float kap = diffusion_;
    const float depth = desktop_mod_depth_;"""),
 ("LFO_2, 50.0f, krt", "LFO_2, 50.0f * depth, krt"),
 ("LFO_1, 40.0f, krt", "LFO_1, 40.0f * depth, krt"),
 ("  inline void set_amount(float amount)", """  void SetDesktopMod(float hz, float depth) {
    engine_.SetDesktopLFOFrequency(LFO_1, hz / 48000.0f);
    engine_.SetDesktopLFOFrequency(LFO_2, hz * 0.6f / 48000.0f);
    desktop_mod_depth_ = depth;
  }
  inline void set_amount(float amount)"""),
 ("  float amount_;", "  float desktop_mod_depth_ = 1.0f;\n  float amount_;")
])
edit("string_synth_part.h", [
 ("  void SetExternalOnly(bool enabled)", """  void SetDesktopFx(const float* params, bool enabled, bool freeze) {
    desktop_fx_enabled_ = enabled;
    desktop_freeze_ = freeze;
    for (int i = 0; i < 8; ++i) desktop_fx_[i] = params[i];
  }
  void SetExternalOnly(bool enabled)"""),
 ("  bool external_only_ = false;", """  bool external_only_ = false;
  bool desktop_fx_enabled_ = false;
  bool desktop_freeze_ = false;
  float desktop_fx_[8]{};
  float freeze_mix_ = 0.0f;""")
])
edit("string_synth_part.cc", [
 ("      reverb_.Process(out, aux, size);", """      if (desktop_fx_enabled_) {
        const float* p = desktop_fx_;
        freeze_mix_ += 0.02f * ((desktop_freeze_ ? 1.0f : 0.0f) - freeze_mix_);
        const float rt = 0.30f + 0.69f * (1.0f - (1.0f-p[0])*(1.0f-p[0]));
        reverb_.set_time(rt + (0.999f-rt)*freeze_mix_);
        reverb_.set_diffusion(0.10f+0.65f*p[1]);
        const float lp = 0.04f+0.94f*(1.0f-p[2]);
        reverb_.set_lp(lp+(0.999f-lp)*freeze_mix_);
        reverb_.set_input_gain(0.4f*p[3]*(1.0f-freeze_mix_));
        reverb_.SetDesktopMod(0.02f*powf(250.0f,p[4]),p[5]*(1.0f-freeze_mix_));
        reverb_.set_amount(external_only_ ? 1.0f : p[7]);
      } else {
        freeze_mix_ = 0.0f;
        reverb_.SetDesktopMod(0.5f,1.0f);
      }
      // Mix is independent of original/custom parameter mode. External routing mixes once in main.
      reverb_.set_amount(external_only_ ? 1.0f : desktop_fx_[7]);
      reverb_.Process(out, aux, size);
      if (desktop_fx_enabled_) for (size_t i=0;i<size;++i) {
        float mid=0.5f*(out[i]+aux[i]);
        float side=0.5f*(out[i]-aux[i])*desktop_fx_[6];
        out[i]=mid+side;aux[i]=mid-side;
      }""")
])

edit("fx/fx_engine.h", [
 ("  inline void Start(Context* c) {", """  void SetDesktopLFOFrequency(LFOIndex index, float frequency) {
    desktop_lfo_[index] = true;
    desktop_step_[index] = frequency * 32.0f;
  }
  inline void Start(Context* c) {"""),
 ("      c->lfo_value_[1] = lfo_[1].value();\n    }", """      c->lfo_value_[1] = lfo_[1].value();
    }
    for (int i=0;i<2;++i) if (desktop_lfo_[i]) {
      if ((write_ptr_ & 31) == 0) {
        desktop_phase_[i] += desktop_step_[i];
        if (desktop_phase_[i] >= 1.0f) desktop_phase_[i] -= 1.0f;
        desktop_value_[i] = cosf(6.283185307f * desktop_phase_[i]);
      }
      c->lfo_value_[i] = desktop_value_[i];
    }"""),
 ("  stmlib::CosineOscillator lfo_[2];", """  stmlib::CosineOscillator lfo_[2];
  bool desktop_lfo_[2]{};
  float desktop_step_[2]{}, desktop_phase_[2]{}, desktop_value_[2]{1.0f,1.0f};""")
])

# Desktop velocity is captured per resonator voice / chord group, never on master output.
edit("performance_state.h", [
 ("  float tonic;", "  float velocity = 1.0f;\n  float tonic;")
])
edit("part.h", [
 ("  bool voice_memory_ = false;", "  float desktop_velocity_[4]{1.f,1.f,1.f,1.f};\n  bool voice_memory_ = false;")
])
edit("part.cc", [
 ("  if (performance_state.strum || !voice_valid_[active_voice_]) {", """  if (performance_state.strum) desktop_velocity_[active_voice_] = performance_state.velocity;
  if (performance_state.strum || !voice_valid_[active_voice_]) {"""),
 ("        out[i] += out_buffer_[i];\n        aux[i] += aux_buffer_[i];", """        out[i] += out_buffer_[i] * desktop_velocity_[voice];
        aux[i] += aux_buffer_[i] * desktop_velocity_[voice];"""),
 ("        destination[i] += out_buffer_[i] - aux_buffer_[i];", "        destination[i] += (out_buffer_[i] - aux_buffer_[i]) * desktop_velocity_[voice];")
])
edit("string_synth_part.h", [
 ("  float desktop_attack_ = 0.0f;", "  float desktop_velocity_[4]{1.f,1.f,1.f,1.f};\n  float desktop_attack_ = 0.0f;")
])
edit("string_synth_part.cc", [
 ("    envelope_flags[active_group_] = ENVELOPE_FLAG_RISING_EDGE;", """    envelope_flags[active_group_] = ENVELOPE_FLAG_RISING_EDGE;
    desktop_velocity_[active_group_] = performance_state.velocity;"""),
 ("        envelope_values[group] * 0.25f,", "        envelope_values[group] * 0.25f * desktop_velocity_[group],")
])

edit("string_synth_part.h", [
 ("  void SetExternalOnly(bool enabled)", """  void SetDesktopBypass(bool enabled) { desktop_bypass_ = enabled; }
  void SetExternalOnly(bool enabled)"""),
 ("  bool external_only_ = false;", "  bool desktop_bypass_ = false;\n  bool external_only_ = false;")
])
edit("string_synth_part.cc", [
 ("  switch (fx_type_) {", "  if (!desktop_bypass_) switch (fx_type_) {")
])

# Keep string pickup away from the bridge/end nodes and retain a little
# direct string signal in the polyphonic difference output.
edit("part.cc", [
 ("    float position = patch.position;", "    float position = 0.10f + 0.80f * patch.position;"),
 ("      position = patch.position + lfo_value * amount;", "      position = 0.10f + 0.80f * (patch.position + lfo_value * amount);"),
 ("plucker_[voice].Trigger(frequency, filter_cutoff * 8.0f, patch.position);", "plucker_[voice].Trigger(frequency, filter_cutoff * 8.0f, 0.10f + 0.80f * patch.position);"),
 ("        destination[i] += (out_buffer_[i] - aux_buffer_[i]) * desktop_velocity_[voice];", """        const bool strings = model_ != RESONATOR_MODEL_MODAL && model_ != RESONATOR_MODEL_FM_VOICE;
        const float pickup = strings ? 0.85f : 1.0f;
        destination[i] += (out_buffer_[i] - pickup * aux_buffer_[i]) * desktop_velocity_[voice];""")
])

# Desktop Damping: dry short attacks at zero, continuous long tails, hold at max.
edit("part.cc", [
 ("      damping = 0.7f + patch.damping * 0.27f;", "      damping = patch.damping;"),
 ("s.set_damping(damping + string_index * (0.95f - damping));", "s.set_damping(damping >= 0.999f ? 1.0f : damping + string_index * 0.12f * damping * (1.0f - damping));"),
 ("reverb_.set_amount(0.1f + patch.damping * 0.5f);", "reverb_.set_amount(0.6f * patch.damping);")
])
edit("string.cc", [
 ("float rt60 = 0.07f * SemitonesToRatio(lf_damping * 96.0f) * kSampleRate;", "float rt60 = 0.015f * powf(1600.0f, lf_damping) * kSampleRate;")
])
edit("fm_voice.cc", [
 ("float amplitude_rt60 = 0.1f * SemitonesToRatio(damping_ * 96.0f) * kSampleRate;", "float amplitude_rt60 = 0.015f * powf(2000.0f, damping_) * kSampleRate;"),
 ("float brightness_rt60 = 0.1f * SemitonesToRatio(damping_ * 84.0f) * kSampleRate;", "float brightness_rt60 = 0.015f * powf(1000.0f, damping_) * kSampleRate;")
])
edit("string_synth_part.cc", [
 ("float decay_time = SemitonesToRatio(decay * 84.0f) * 0.180f * period;", "float decay_time = 0.015f * powf(2000.0f, decay) * period;"),
 ("float decay_rate = 1.0f / decay_time;", "float hold = fmaxf(0.0f, (shape - 0.95f) * 20.0f);\n  float decay_rate = (1.0f - hold) / decay_time;")
])
edit("resonator.cc", [
 ("  float brightness_attenuation = 1.0f - structure_;", """  // Extend modal decay near the endpoint without an unstable lossless SVF.
  float sustain = fmaxf(0.0f, (damping_ - 0.95f) * 20.0f);
  q *= (0.25f + 0.75f * damping_) * (1.0f + 99.0f * sustain * sustain);
  float brightness_attenuation = 1.0f - structure_;"""),
 ("  float q_loss_damping_rate =", "  q_loss += sustain * (1.0f - q_loss);\n  float q_loss_damping_rate =")
])
