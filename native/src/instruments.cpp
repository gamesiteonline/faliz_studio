// FALIZ STUDIO — instruments implementation.
#include "instruments.h"
#include <cmath>

namespace faliz {

// ---- SampleLibrary ----
int32_t SampleLibrary::add(std::shared_ptr<Sample> s) {
  for (int i = 1; i < kSlots; ++i) {
    if (!slots_[i]) { slots_[i] = std::move(s); used_++; return i; }
  }
  return -1;
}
std::shared_ptr<Sample> SampleLibrary::get(int32_t id) const {
  if (id <= 0 || id >= kSlots) return nullptr;
  return slots_[id];
}
void SampleLibrary::clear(int32_t id) {
  if (id > 0 && id < kSlots && slots_[id]) { slots_[id].reset(); used_--; }
}

// ---- SynthVoice ----
static Wave waveFrom(float v) {
  int i = (int)clampf(v, 0.f, 5.f);
  return (Wave)i;
}

void SynthVoice::noteOn(int p, float vel, const float* pr, double sr, float portaMs) {
  active = true;
  pitch = p;
  targetFreq = midiToHz((float)p + pr[24]); // pitch param (semitones)
  if (portaMs > 1.0f && freq > 0.0) {
    // glide from current frequency
  } else {
    freq = targetFreq;
  }
  osc1[0].reset(0.0); osc1[1].reset(0.33); osc1[2].reset(0.66);
  osc2[0].reset(0.17); osc2[1].reset(0.5); osc2[2].reset(0.83);
  const float a = pr[11] > 0 ? pr[11] : 0.005f, d = pr[12] > 0 ? pr[12] : 0.2f;
  const float s = pr[13] >= 0 ? pr[13] : 0.7f, r = pr[14] > 0 ? pr[14] : 0.3f;
  amp.setSampleRate((float)sr);
  amp.set(a, d, s, r);
  amp.reset();
  amp.noteOn();
  filt.setSampleRate((float)sr);
  filt.set(pr[15] > 0 ? pr[15] : 0.01f, pr[16] > 0 ? pr[16] : 0.3f,
           pr[17] >= 0 ? pr[17] : 0.4f, pr[18] > 0 ? pr[18] : 0.25f);
  filt.reset();
  filt.noteOn();
  filter.setSampleRate(sr);
  filter.setCutoff(pr[7] > 0 ? pr[7] : 3000.f);
  filter.setResonance(pr[8]);
  filter.reset();
  velocity = vel;
  age = 0;
  lfoPhase = 0;
}

void SynthVoice::noteOff() {
  amp.noteOff();
  filt.noteOff();
}

float SynthVoice::render(const float* pr, double sr) {
  if (!active) return 0.0f;
  age++;
  const float glide = pr[6] > 0 ? (float)(1.0 - std::exp(-1.0 / (0.001 * pr[6] * sr))) : 1.0f;
  freq += (targetFreq - freq) * glide;

  const int uniCount = 1 + (int)clampf(pr[4], 0.f, 2.f);
  const float detuneCents = pr[5] > 0 ? pr[5] : 0.f;
  Wave w1 = waveFrom(pr[0]);
  Wave w2 = waveFrom(pr[1]);
  const float osc2Level = clampf(pr[3], 0.f, 1.f);
  const float osc2Detune = pr[2];

  float sig = 0.0f;
  float gainNorm = 0.0f;
  for (int u = 0; u < uniCount; ++u) {
    const float spread = uniCount > 1 ? ((float)u / (float)(uniCount - 1) - 0.5f) : 0.0f;
    const float cents = spread * detuneCents * 2.0f;
    const double f = freq * std::pow(2.0, cents / 1200.0);
    osc1[u].setFreq(f, sr);
    osc2[u].setFreq(f * std::pow(2.0, osc2Detune / 1200.0), sr);
    sig += osc1[u].tick(w1) * 0.6f;
    sig += osc2[u].tick(w2) * 0.6f * osc2Level;
    gainNorm += 0.6f + 0.6f * osc2Level;
  }
  if (gainNorm > 0) sig /= gainNorm;

  // filter envelope + LFO
  const float fe = filt.tick();
  const float feAmt = pr[10]; // 0..1 -> up to +5 octaves
  float cutoff = pr[7] > 0 ? pr[7] : 3000.f;
  cutoff *= std::pow(2.0f, fe * feAmt * 4.0f);
  lfoPhase += (pr[19] > 0 ? pr[19] : 0.f) / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  const float lfo = std::sin(lfoPhase * (float)kTwoPi) * pr[20];
  const int lfoTarget = (int)pr[21];
  if (lfoTarget == 1) cutoff *= std::pow(2.0f, lfo * 2.0f);
  filter.setCutoff(clampf(cutoff, 20.f, (float)sr * 0.45f));
  filter.setResonance(pr[8]);
  sig = filter.process(sig);

  float ampVal = amp.tick();
  if (lfoTarget == 2) ampVal *= clampf(1.0f + lfo, 0.f, 1.f);
  float out = sig * ampVal * velocity * clampf(pr[22] >= 0 ? pr[22] : 0.8f, 0.f, 1.5f);
  if (!amp.active()) active = false;
  if (!std::isfinite(out)) { out = 0; active = false; }
  return out;
}

// ---- Synthesizer ----
void Synthesizer::noteOn(int pitch, float vel, const float* params, double sr, int limit) {
  int limitV = limit > 0 ? std::min(limit, kMaxSynthVoices) : kMaxSynthVoices;
  // retrigger same pitch if present
  for (auto& v : voices) if (v.active && v.pitch == pitch) v.noteOff();
  int freeIdx = -1;
  for (int i = 0; i < limitV; ++i) if (!voices[i].active) { freeIdx = i; break; }
  if (freeIdx < 0) {
    int oldest = 0;
    for (int i = 1; i < limitV; ++i) if (voices[i].age > voices[oldest].age) oldest = i;
    freeIdx = oldest;
  }
  voices[freeIdx].noteOn(pitch, vel, params, sr, params[6]);
}

void Synthesizer::noteOff(int pitch) {
  for (auto& v : voices) if (v.active && v.pitch == pitch) v.noteOff();
}

void Synthesizer::allOff() { for (auto& v : voices) v.active = false; }

void Synthesizer::render(const float* params, double sr, float* outL, float* outR, int frames) {
  for (int i = 0; i < kMaxSynthVoices; ++i) {
    auto& v = voices[i];
    if (!v.active) continue;
    for (int n = 0; n < frames; ++n) {
      float s = v.render(params, sr);
      outL[n] += s;
      outR[n] += s;
    }
  }
}

int Synthesizer::activeCount() const {
  int c = 0; for (auto& v : voices) if (v.active) c++; return c;
}

// ---- SamplerVoice ----
void SamplerVoice::noteOn(int p, float vel, int32_t sid, const float* pr, double sr,
                          double sampleRate) {
  active = true;
  pitch = p;
  sampleId = sid;
  pos = 0.0;
  const float root = pr[23] > 0 ? pr[23] : 60.f;
  const double semis = (double)p - (double)root + (double)pr[24];
  rate = std::pow(2.0, semis / 12.0) * (sampleRate / sr);
  velocity = vel;
  age = 0;
  env.setSampleRate((float)sr);
  env.set(pr[11] > 0 ? pr[11] : 0.002f, pr[12] > 0 ? pr[12] : 0.5f,
          pr[13] >= 0 ? pr[13] : 1.0f, pr[14] > 0 ? pr[14] : 0.15f);
  env.reset();
  env.noteOn();
  looping = pr[25] > 0.5f;
}

void SamplerVoice::noteOff() { env.noteOff(); }

void SamplerVoice::render(std::shared_ptr<Sample> s, const float* pr, double sr,
                          float* outL, float* outR) {
  if (!active) return;
  if (!s) { active = false; return; }
  age++;
  const float gain = clampf(pr[22] >= 0 ? pr[22] : 0.8f, 0.f, 2.f);
  const double total = (double)s->frames;
  double loopA = s->loopStart > 0 ? s->loopStart : 0.0;
  double loopB = s->loopEnd > loopA + 8 ? s->loopEnd : total;
  if (!looping || loopB <= loopA + 8) { loopA = 0; loopB = total; }

  for (int i = 0; i < 1; ++i) { // mono write pace; caller loops
    if (pos >= loopB) {
      if (looping) pos = loopA + std::fmod(pos - loopA, loopB - loopA);
      else { active = false; return; }
    }
    const size_t i0 = (size_t)pos;
    const size_t i1 = std::min(i0 + 1, s->frames - 1);
    const float frac = (float)(pos - (double)i0);
    float l = 0, r = 0;
    if (s->channels == 2) {
      l = s->data[i0 * 2] * (1 - frac) + s->data[i1 * 2] * frac;
      r = s->data[i0 * 2 + 1] * (1 - frac) + s->data[i1 * 2 + 1] * frac;
    } else {
      l = r = s->data[i0] * (1 - frac) + s->data[i1] * frac;
    }
    const float e = env.tick() * velocity * gain;
    outL[0] += l * e;
    outR[0] += r * e;
    pos += rate;
    if (!env.active() && env.stage == Adsr::Idle) { active = false; return; }
  }
}

void Sampler::noteOn(int pitch, float vel, int32_t sampleId, const float* params, double sr,
                     double sampleRate, int limit) {
  int limitV = limit > 0 ? std::min(limit, kMaxSamplerVoices) : kMaxSamplerVoices;
  int freeIdx = -1;
  for (int i = 0; i < limitV; ++i) if (!voices[i].active) { freeIdx = i; break; }
  if (freeIdx < 0) {
    int oldest = 0;
    for (int i = 1; i < limitV; ++i) if (voices[i].age > voices[oldest].age) oldest = i;
    freeIdx = oldest;
  }
  voices[freeIdx].noteOn(pitch, vel, sampleId, params, sr, sampleRate);
}

void Sampler::noteOff(int pitch) {
  for (auto& v : voices) if (v.active && v.pitch == pitch) v.noteOff();
}
void Sampler::allOff() { for (auto& v : voices) v.active = false; }

void Sampler::render(SampleLibrary& lib, const float* params, double sr, float* outL,
                     float* outR, int frames) {
  for (auto& v : voices) {
    if (!v.active) continue;
    auto s = lib.get(v.sampleId);
    if (!s) { v.active = false; continue; }
    for (int n = 0; n < frames && v.active; ++n) {
      v.render(s, params, sr, outL + n, outR + n);
    }
  }
}
int Sampler::activeCount() const {
  int c = 0; for (auto& v : voices) if (v.active) c++; return c;
}

// ---- DrumKit ----
void DrumVoice::noteOn(int32_t sid, float vel, float g, float p) {
  active = true; sampleId = sid; pos = 0; gain = g * vel; pan = p; age = 0;
}
void DrumVoice::render(std::shared_ptr<Sample> s, double sampleRate, double sr,
                       float* outL, float* outR) {
  if (!active || !s) { if (!s) active = false; return; }
  if (pos >= (double)s->frames) { active = false; return; }
  const size_t i0 = (size_t)pos;
  const size_t i1 = std::min(i0 + 1, s->frames - 1);
  const float frac = (float)(pos - (double)i0);
  const double rate = sampleRate / sr;
  float l, r;
  if (s->channels == 2) {
    l = s->data[i0 * 2] * (1 - frac) + s->data[i1 * 2] * frac;
    r = s->data[i0 * 2 + 1] * (1 - frac) + s->data[i1 * 2 + 1] * frac;
  } else {
    l = r = s->data[i0] * (1 - frac) + s->data[i1] * frac;
  }
  const float lg = gain * (pan <= 0 ? 1.0f : 1.0f - pan * 0.7f);
  const float rg = gain * (pan >= 0 ? 1.0f : 1.0f + pan * 0.7f);
  *outL += l * lg;
  *outR += r * rg;
  pos += rate;
}
void DrumKit::trigger(int32_t sid, float vel, float gain, float pan) {
  int idx = -1;
  for (int i = 0; i < kMaxDrumVoices; ++i) if (!voices[i].active) { idx = i; break; }
  if (idx < 0) {
    int oldest = 0;
    for (int i = 1; i < kMaxDrumVoices; ++i) if (voices[i].age > voices[oldest].age) oldest = i;
    idx = oldest;
  }
  voices[idx].noteOn(sid, vel, gain, pan);
}
void DrumKit::allOff() { for (auto& v : voices) v.active = false; }
void DrumKit::render(SampleLibrary& lib, double sr, float* outL, float* outR, int frames) {
  for (auto& v : voices) {
    if (!v.active) continue;
    auto s = lib.get(v.sampleId);
    if (!s) { v.active = false; continue; }
    for (int n = 0; n < frames && v.active; ++n) {
      v.render(s, (double)s->sampleRate, sr, outL + n, outR + n);
    }
    v.age++;
  }
}
int DrumKit::activeCount() const {
  int c = 0; for (auto& v : voices) if (v.active) c++; return c;
}

// ---- presets ----
struct SynthPreset { const char* name; float p[32]; };

static const SynthPreset kPresets[] = {
  {"Analog Lead",   {1,1,7,0.5f,1,10,20,4200,0.35f,0,0.55f,0.01f,0.25f,0.6f,0.3f,0.02f,0.4f,0.3f,0.3f,4.5f,0.15f,0,0.75f,60,0,0,0,16}},
  {"Warm Pad",      {1,3,-8,0.7f,2,18,40,1800,0.2f,0,0.35f,0.6f,1.4f,0.8f,1.8f,0.8f,1.5f,0.6f,1.2f,0.35f,0.3f,1,0.7f,60,0,0,0,16}},
  {"808 Bass",      {0,0,0,0.0f,0,0,30,900,0.35f,0,0.5f,0.002f,0.9f,0.85f,0.5f,0.002f,0.4f,0.2f,0.4f,0,0,0,0.9f,60,-24,0,0,8}},
  {"Saw Bass",      {1,2,-12,0.35f,1,6,10,1200,0.28f,0,0.6f,0.004f,0.35f,0.75f,0.18f,0.005f,0.25f,0.4f,0.2f,0,0,0,0.8f,60,-12,0,0,12}},
  {"Pluck",         {1,3,12,0.25f,1,4,0,5200,0.25f,0,0.7f,0.003f,0.22f,0.0f,0.14f,0.005f,0.18f,0.0f,0.16f,0,0,0,0.8f,60,0,0,16}},
  {"Bright Keys",   {2,1,-5,0.35f,1,3,0,6000,0.15f,0,0.45f,0.002f,0.9f,0.4f,0.5f,0.01f,0.9f,0.3f,0.5f,0,0,0,0.75f,60,0,0,16}},
  {"Hollow Square", {2,5,0,0.0f,0,0,0,3000,0.3f,0,0.3f,0.01f,0.3f,0.7f,0.4f,0.02f,0.4f,0.5f,0.4f,5.0f,0.2f,0,0.7f,60,0,0,12}},
  {"Choir Synth",   {3,0,5,0.5f,2,12,25,2600,0.15f,0,0.3f,0.35f,0.9f,0.85f,1.1f,0.5f,1.1f,0.75f,0.9f,0.5f,0.4f,1,0.72f,60,0,0,16}},
  {"Detuned Lead",  {1,1,12,0.6f,2,25,15,5200,0.4f,0,0.5f,0.008f,0.3f,0.7f,0.28f,0.01f,0.4f,0.4f,0.28f,0.3f,0.15f,0,0.72f,60,0,0,16}},
  {"Soft Sine",     {0,0,0,0.0f,0,0,0,5000,0.1f,0,0.2f,0.03f,0.5f,0.9f,0.4f,0.05f,0.5f,0.8f,0.4f,0,0,0,0.8f,60,0,0,16}},
  {"Sub Pluck",     {0,1,0,0.3f,1,0,0,600,0.2f,0,0.8f,0.002f,0.18f,0.0f,0.2f,0.002f,0.15f,0.0f,0.2f,0,0,0,0.85f,60,-24,0,0,12}},
  {"Tremolo Pad",   {3,3,10,0.5f,2,14,30,2200,0.2f,0,0.3f,0.5f,1.2f,0.9f,1.4f,0.4f,1.2f,0.8f,1.0f,5.5f,0.5f,2,0.7f,60,0,0,16}},
  {"Aggressive Bass",{1,2,0,0.5f,1,8,5,1400,0.45f,0,0.65f,0.002f,0.28f,0.7f,0.16f,0.002f,0.2f,0.5f,0.18f,0,0,0,0.8f,60,-12,0,0,8}},
  {"Airy Pad",      {0,3,9,0.6f,2,20,45,3200,0.1f,0,0.25f,0.9f,1.8f,0.85f,2.2f,1.0f,2.0f,0.7f,1.8f,0.25f,0.2f,1,0.68f,60,0,0,16}},
};

const char* synthPresetName(int i) {
  if (i < 0 || i >= (int)(sizeof(kPresets) / sizeof(kPresets[0]))) return "Init";
  return kPresets[i].name;
}
int synthPresetCount() { return (int)(sizeof(kPresets) / sizeof(kPresets[0])); }

void applySynthPreset(int index, float* params, int32_t* instrument) {
  if (index < 0 || index >= synthPresetCount()) return;
  *instrument = 0;
  for (int i = 0; i < 32; ++i) params[i] = (i < 27) ? kPresets[index].p[i] : 0.0f;
}

void applySamplerPreset(int index, float* params, int32_t* instrument, int32_t* sampleId) {
  // Sampler presets are defined by the Dart sound library; C++ only sets sane defaults.
  *instrument = 1;
  params[11] = 0.002f; params[12] = 0.6f; params[13] = 0.9f; params[14] = 0.2f;
  params[22] = 0.9f;
  *sampleId = *sampleId;
}

} // namespace faliz
