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
