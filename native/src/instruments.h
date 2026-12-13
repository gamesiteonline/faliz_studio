// FALIZ STUDIO — instruments: subtractive synth, sampler, drum kit.
#pragma once
#include "dsp.h"
#include "scene.h"
#include <memory>
#include <vector>

namespace faliz {

struct Sample {
  std::vector<float> data;   // interleaved stereo
  int channels = 2;
  int sampleRate = 48000;
  size_t frames = 0;
  double loopStart = 0, loopEnd = 0;
  std::string name;
  float lengthSeconds() const { return (float)frames / (float)std::max(1, sampleRate); }
};

class SampleLibrary {
 public:
  static constexpr int kSlots = 512;
  int32_t add(std::shared_ptr<Sample> s);
  std::shared_ptr<Sample> get(int32_t id) const;
  void clear(int32_t id);
  int32_t count() const { return used_; }
 private:
  std::shared_ptr<Sample> slots_[kSlots];
  int32_t used_ = 0;
};

struct SynthVoice {
  bool active = false;
  int pitch = -1;
  double freq = 440.0, targetFreq = 440.0;
  Oscillator osc1[3], osc2[3];
  Adsr amp, filt;
  LadderFilter filter;
  float velocity = 1.0f;
  int age = 0;
  float lfoPhase = 0.0f;
  float pan = 0.0f;

  void noteOn(int p, float vel, const float* params, double sr, float portaMs);
  void noteOff();
  float render(const float* params, double sr);
};

struct SamplerVoice {
  bool active = false;
  int pitch = -1;
  int32_t sampleId = -1;
  double pos = 0.0, rate = 1.0;
  float velocity = 1.0f;
  Adsr env;
  int age = 0;
  bool looping = false;
  float pan = 0.0f;

  void noteOn(int p, float vel, int32_t sid, const float* params, double sr, double sampleRate);
  void noteOff();
  void render(std::shared_ptr<Sample> s, const float* params, double sr, float* outL, float* outR);
};

struct DrumVoice {
  bool active = false;
  int32_t sampleId = -1;
  double pos = 0.0;
  float gain = 1.0f;
  float pan = 0.0f;
  int age = 0;
  void noteOn(int32_t sid, float vel, float gain, float pan);
  void render(std::shared_ptr<Sample> s, double sampleRate, double sr, float* outL, float* outR);
};

class Synthesizer {
 public:
  SynthVoice voices[kMaxSynthVoices];
  void noteOn(int pitch, float vel, const float* params, double sr, int limit);
  void noteOff(int pitch);
  void allOff();
  void render(const float* params, double sr, float* outL, float* outR, int frames);
  int activeCount() const;
};

class Sampler {
 public:
  SamplerVoice voices[kMaxSamplerVoices];
  void noteOn(int pitch, float vel, int32_t sampleId, const float* params, double sr,
              double sampleRate, int limit);
  void noteOff(int pitch);
  void allOff();
  void render(SampleLibrary& lib, const float* params, double sr, float* outL, float* outR,
              int frames);
  int activeCount() const;
};

class DrumKit {
 public:
  DrumVoice voices[kMaxDrumVoices];
  void trigger(int32_t sampleId, float vel, float gain, float pan);
  void allOff();
  void render(SampleLibrary& lib, double sr, float* outL, float* outR, int frames);
  int activeCount() const;
};

// Factory presets (index -> name), applied through faliz_preset_apply.
const char* synthPresetName(int index);
int synthPresetCount();
void applySynthPreset(int index, float* params, int32_t* instrument);
void applySamplerPreset(int index, float* params, int32_t* instrument, int32_t* sampleId);

} // namespace faliz
