// FALIZ STUDIO — native engine tests. Runs on-device (no gtest dependency).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>

#include "faliz_engine.h"
#include "engine.h"
#include "wav.h"

using namespace faliz;

static int gFail = 0;
static int gPass = 0;

#define CHECK(cond, msg)                                     \
  do {                                                       \
    if (cond) {                                              \
      ++gPass;                                               \
    } else {                                                 \
      ++gFail;                                               \
      std::printf("  FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); \
    }                                                        \
  } while (0)

static std::string tmpPath(const char* name) {
  const char* dir = std::getenv("TMPDIR");
  return std::string(dir ? dir : "/data/local/tmp") + "/faliz_test_" + name;
}

static bool allFinite(const float* b, int n) {
  for (int i = 0; i < n; ++i)
    if (!std::isfinite(b[i])) return false;
  return true;
}

static float rms(const std::vector<float>& v) {
  if (v.empty()) return 0.0f;
  double s = 0.0;
  for (float x : v) s += (double)x * x;
  return (float)std::sqrt(s / (double)v.size());
}

// ---------------------------------------------------------------------------
static void testWavRoundtrip() {
  std::printf("[wav] roundtrip 16/24/32f\n");
  const int sr = 48000, frames = 4800;
  std::vector<float> src(frames * 2);
  for (int i = 0; i < frames; ++i) {
    src[i * 2] = 0.4f * std::sin(2.0 * M_PI * 440.0 * i / sr);
    src[i * 2 + 1] = 0.3f * std::sin(2.0 * M_PI * 660.0 * i / sr);
  }
  for (int bits : {16, 24, 32}) {
    std::string path = tmpPath(bits == 16 ? "rt16.wav" : bits == 24 ? "rt24.wav" : "rt32.wav");
    std::string err;
    CHECK(wavWrite(path, src, 2, sr, bits, &err), "wavWrite");
    std::vector<float> got;
    WavInfo info;
    CHECK(wavRead(path, got, info, &err), "wavRead");
    CHECK(info.sampleRate == sr && info.channels == 2, "wav header sr/ch");
    CHECK(got.size() == src.size(), "wav frame count");
    float maxErr = 0.0f;
    for (size_t i = 0; i < got.size(); ++i) maxErr = std::max(maxErr, std::fabs(got[i] - src[i]));
    const float tol = bits == 16 ? 1.0f / 32768.0f : bits == 24 ? 1.0f / 8388608.0f : 1e-6f;
    CHECK(maxErr <= tol * 2.0f, "wav quantization within tolerance");
    std::remove(path.c_str());
  }
}

// ---------------------------------------------------------------------------
static void testSynthRender() {
  std::printf("[synth] note render\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.metronome = false;
    TrackState t;
    t.id = 1; t.slot = 0; t.type = 1; t.instrument = 0; t.volume = 0.8f;
    t.inst[0] = 0.5f;  // waveform
    t.inst[1] = 0.5f;  // detune
    t.inst[2] = 0.4f;  // sub
    t.inst[6] = 2000.f; // cutoff
    t.inst[7] = 3000.f;
    t.inst[8] = 0.3f;  // resonance
    t.inst[11] = 0.004f; // attack
    t.inst[12] = 0.35f;  // decay
    t.inst[13] = 0.9f;   // sustain
    t.inst[14] = 0.25f;  // release
    t.inst[22] = 0.8f;
    t.inst[23] = 60.f;
    s.tracks.push_back(t);
  });
  e.panic();
  e.noteOn(1, 60, 1.0f);
  std::vector<float> l(256), r(256), all;
  for (int i = 0; i < 200; ++i) {
    e.process(l.data(), r.data(), 256);
    CHECK(allFinite(l.data(), 256), "synth finite");
    all.insert(all.end(), l.begin(), l.end());
  }
  float level = rms(all);
  std::printf("  synth rms=%.4f peak=%.4f voices=%d\n", level, e.masterPeak(0), e.activeVoices());
  CHECK(level > 0.01f, "synth produces signal");
  CHECK(level < 1.2f, "synth not exploding");
  CHECK(e.activeVoices() > 0, "voices active");
  e.noteOff(1, 60);
  for (int i = 0; i < 400; ++i) e.process(l.data(), r.data(), 256);
  CHECK(e.activeVoices() == 0, "release frees voice");
  CHECK(allFinite(l.data(), 256), "post-release finite");
}

// ---------------------------------------------------------------------------
static void testSequencer() {
  std::printf("[seq] transport + scheduled notes\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.bpm = 140.0;
    s.metronome = false;
    TrackState t;
    t.id = 2; t.slot = 0; t.type = 1; t.instrument = 0;
    t.inst[6] = 3000.f; t.inst[7] = 4000.f; t.inst[8] = 0.2f;
    t.inst[11] = 0.002f; t.inst[12] = 0.2f; t.inst[13] = 0.8f; t.inst[14] = 0.2f;
    t.inst[22] = 0.8f;
    for (int i = 0; i < 4; ++i) {
      NoteEv n;
      n.id = i + 1; n.pitch = 60 + i * 3; n.start = i * 0.5; n.length = 0.4; n.velocity = 0.9f;
      t.notes.push_back(n);
    }
    s.tracks.push_back(t);
  });
  e.stopTransport();
  e.seek(0.0);
  e.play();
  std::vector<float> l(256), r(256), all;
  const int blocks = (int)std::ceil(48000 * 2.0 / 256);
  for (int i = 0; i < blocks; ++i) {
    e.process(l.data(), r.data(), 256);
    CHECK(allFinite(l.data(), 256), "seq finite");
    all.insert(all.end(), l.begin(), l.end());
  }
  std::printf("  seq pos=%.3f beats level=%.4f\n", e.positionBeats(), rms(all));
  CHECK(e.positionBeats() > 3.5, "transport advances");
  CHECK(rms(all) > 0.005f, "sequenced audio audible");
  e.stopTransport();
  CHECK(e.positionBeats() == 0.0, "stop rezeros");
}

// ---------------------------------------------------------------------------
static void testEffects() {
  std::printf("[fx] insert + master chain stability\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.metronome = false;
    TrackState t;
    t.id = 3; t.slot = 0; t.type = 1; t.instrument = 0;
    t.inst[6] = 4000.f; t.inst[7] = 5000.f; t.inst[11] = 0.002f;
    t.inst[13] = 0.9f; t.inst[14] = 0.2f; t.inst[22] = 0.7f;
    s.tracks.push_back(t);
    int types[] = {FALIZ_FX_REVERB, FALIZ_FX_DELAY, FALIZ_FX_CHORUS,
                   FALIZ_FX_COMPRESSOR, FALIZ_FX_EQ, FALIZ_FX_LIMITER};
    int slot = 0;
    for (int ty : types) {
      FxDef f;
      f.id = 100 + slot; f.trackId = 3; f.type = ty; f.slot = slot++;
      f.params[0] = 0.6f; f.params[1] = 0.4f; f.params[2] = 0.3f; f.params[8] = 0.5f;
      s.fx.push_back(f);
    }
    FxDef m;
    m.id = 900; m.trackId = -1; m.type = FALIZ_FX_REVERB; m.slot = 0;
    m.params[8] = 0.4f;
    s.fx.push_back(m);
  });
  e.panic();
  e.noteOn(3, 60, 1.0f);
  std::vector<float> l(256), r(256);
  float peak = 0.0f;
  for (int i = 0; i < 400; ++i) {
    e.process(l.data(), r.data(), 256);
    CHECK(allFinite(l.data(), 256), "fx finite");
    for (int k = 0; k < 256; ++k) peak = std::max(peak, std::fabs(l[k]));
  }
  std::printf("  fx peak=%.3f\n", peak);
  CHECK(peak > 0.005f, "fx chain passes signal");
  CHECK(peak < 1.5f, "fx chain bounded");
}

// ---------------------------------------------------------------------------
static void testSamplerAndDrums() {
  std::printf("[sampler] load + pitch playback; [drums] pattern\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);

  // Generate a 0.5 s sine "kick" sample.
  std::string path = tmpPath("kick.wav");
  std::vector<float> pcm(24000 * 2, 0.0f);
  for (int i = 0; i < 24000; ++i) {
    float env = std::exp(-i / 6000.0f);
    float v = 0.8f * env * std::sin(2.0 * M_PI * (90.0 - 40.0 * i / 24000.0) * i / 48000.0);
    pcm[i * 2] = pcm[i * 2 + 1] = v;
  }
  std::string err;
  CHECK(wavWrite(path, pcm, 2, 48000, 24, &err), "write sample wav");
  int32_t sid = e.loadSample(path);
  CHECK(sid >= 0, "load sample");
  CHECK(e.getSample(sid) != nullptr, "sample lookup");

  e.edit([sid](Scene& s) {
    s.metronome = false;
    TrackState t;
    t.id = 4; t.slot = 0; t.type = 0; t.instrument = 1;
    t.samplerSample = sid;
    t.inst[22] = 0.9f;
    s.tracks.push_back(t);
    TrackState d;
    d.id = 5; d.slot = 1; d.type = 2; d.stepCount = 16;
    d.steps.resize(16);
    for (int i = 0; i < 16; i += 4) {
      d.steps[i].on = true;
      d.steps[i].velocity = 0.9f;
      d.steps[i].drumPad = 0;
    }
    d.drumMap.push_back({0, sid});
    Clip c; c.id = 50; c.trackId = 5; c.type = 1; c.start = 0; c.length = 8;
    d.clips.push_back(c);
    s.tracks.push_back(d);
  });
  e.noteOn(4, 60, 1.0f);
  std::vector<float> l(256), r(256);
  float peak = 0.0f;
  for (int i = 0; i < 120; ++i) {
    e.process(l.data(), r.data(), 256);
    for (int k = 0; k < 256; ++k) peak = std::max(peak, std::fabs(l[k]));
  }
  CHECK(peak > 0.01f, "sampler plays");
  e.panic();

  e.seek(0.0);
  e.play();
  peak = 0.0f;
  for (int i = 0; i < 300; ++i) {
    e.process(l.data(), r.data(), 256);
    for (int k = 0; k < 256; ++k) peak = std::max(peak, std::fabs(l[k]));
  }
  std::printf("  sampler peak=%.3f drum peak=%.3f\n", peak, peak);
  CHECK(peak > 0.01f, "drum pattern audible");
  e.stopTransport();
  std::remove(path.c_str());
}

// ---------------------------------------------------------------------------
static void testOfflineRender() {
  std::printf("[render] offline WAV export\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.bpm = 120.0;
    s.metronome = false;
    TrackState t;
    t.id = 6; t.slot = 0; t.type = 1; t.instrument = 0;
    t.inst[6] = 5000.f; t.inst[7] = 6000.f; t.inst[11] = 0.002f;
    t.inst[13] = 0.9f; t.inst[14] = 0.1f;
    for (int i = 0; i < 8; ++i) {
      NoteEv n; n.id = i + 1; n.pitch = 48 + i * 4; n.start = i * 0.5; n.length = 0.45;
      t.notes.push_back(n);
    }
    s.tracks.push_back(t);
  });
  std::string out = tmpPath("render.wav");
  std::string err;
  CHECK(e.renderWav(out, 0.0, 4.0, 44100, 2, 24, true, true, -1, &err), "renderWav");
  WavInfo info;
  CHECK(wavReadHeader(out, info), "render header");
  std::printf("  render: %d Hz %d ch %zu frames\n", info.sampleRate, info.channels, info.frames);
  CHECK(info.sampleRate == 44100 && info.channels == 2, "render format");
  CHECK(info.frames == (size_t)(2.0 * 44100), "render duration");
  CHECK(e.positionBeats() == 0.0, "render restores position");

  std::string stem = tmpPath("stem.wav");
  CHECK(e.renderWav(stem, 0.0, 2.0, 48000, 2, 16, false, true, 6, &err), "render stem");
  CHECK(wavReadHeader(stem, info), "stem header");
  std::remove(out.c_str());
  std::remove(stem.c_str());
}

// ---------------------------------------------------------------------------
static void testAutomationAndRecording() {
  std::printf("[auto] lane eval; [rec] ring buffer + writer\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.metronome = false;
    TrackState t;
    t.id = 7; t.slot = 0; t.type = 1;
    t.inst[6] = 4000.f; t.inst[7] = 4000.f; t.inst[11] = 0.002f;
    s.tracks.push_back(t);
    AutoLane l;
    l.id = 1; l.trackId = 7; l.target = 0;
    l.points.push_back({0.0, 0.0f});
    l.points.push_back({4.0, 1.0f});
    s.lanes.push_back(l);
  });
  e.panic();
  e.noteOn(7, 60, 1.0f);
  std::vector<float> l(256), r(256);
  for (int i = 0; i < 50; ++i) e.process(l.data(), r.data(), 256);
  CHECK(allFinite(l.data(), 256), "automation finite");

  std::string rec = tmpPath("rec.wav");
  CHECK(e.startRecording(rec, 1, 24), "start recording");
  std::vector<float> in(48000 + 512, 0.0f);
  for (int i = 0; i < 48000; ++i) in[i] = 0.5f * std::sin(2.0 * M_PI * 220.0 * i / 48000.0);
  for (int off = 0; off < 48000; off += 512) e.pushInput(in.data() + off, 512, 1);
  e.stopRecording();
  CHECK(e.recordedFrames() > 40000, "recorded frames captured");
  WavInfo info;
  CHECK(wavReadHeader(rec, info), "recording header");
  std::printf("  recorded %zu frames, file %d Hz %d ch\n", e.recordedFrames(), info.sampleRate,
              info.channels);
  CHECK(info.sampleRate == 48000 && info.channels == 1, "recording format");
  std::remove(rec.c_str());
}

// ---------------------------------------------------------------------------
static void testSceneSnapshots() {
  std::printf("[scene] snapshot isolation + limits\n");
  Engine& e = Engine::instance();
  e.init(48000, 256);
  e.edit([](Scene& s) {
    s.bpm = 90.0;
  });
  Scene a = e.snapshot();
  e.edit([](Scene& s) { s.bpm = 175.0; });
  Scene b = e.snapshot();
  CHECK(a.bpm == 90.0, "old snapshot immutable");
  CHECK(b.bpm == 175.0, "new snapshot updated");
  CHECK(e.tempo() == 175.0, "tempo getter");
}

int main() {
  std::printf("FALIZ STUDIO native engine tests\n");
  testWavRoundtrip();
  testSynthRender();
  testSequencer();
  testEffects();
  testSamplerAndDrums();
  testOfflineRender();
  testAutomationAndRecording();
  testSceneSnapshots();
  Engine::instance().shutdown();
  std::printf("\n%d passed, %d failed\n", gPass, gFail);
  return gFail == 0 ? 0 : 1;
}
