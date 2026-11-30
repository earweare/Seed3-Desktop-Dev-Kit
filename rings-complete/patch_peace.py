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
