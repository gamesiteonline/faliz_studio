// FALIZ STUDIO — immutable scene graph published to the audio thread.
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "dsp.h"

namespace faliz {

constexpr int kMaxTracks = 64;
constexpr int kMaxSlots = 8;         // insert slots per track
constexpr int kMaxSynthVoices = 16;  // per track
constexpr int kMaxSamplerVoices = 32;
constexpr int kMaxDrumVoices = 24;

struct NoteEv {
  int32_t id = 0;
  int32_t clipId = 0;   // 0 = track-level (piano roll clip)
  int32_t pitch = 60;
  double start = 0.0;
  double length = 1.0;
  float velocity = 0.8f;
};

struct Clip {
  int32_t id = 0;
  int32_t trackId = 0;
  int32_t type = 0;      // 0 audio, 1 pattern, 2 midi
  int32_t sampleId = -1;
  int32_t patternId = 0;
  double start = 0.0;
  double length = 4.0;
  double offset = 0.0;   // seconds into audio
  double gainDb = 0.0;
  double fadeIn = 0.0;   // beats
  double fadeOut = 0.0;
  double stretch = 1.0;  // playback rate
  double pitch = 0.0;    // semitones
  bool reverse = false;
  bool loop = false;
  bool selected = false;
};

struct PatternStep {
  int32_t sampleIndex = 0;
  int32_t drumPad = 0;
  float velocity = 0.8f;
  bool on = false;
};

struct AutoPoint { double beat; float value; };
struct AutoLane {
  int32_t id = 0;
  int32_t trackId = 0;
  int32_t target = 0;
  float minV = 0.0f, maxV = 1.0f;
  bool enabled = true;
  std::vector<AutoPoint> points;
};

struct FxDef {
  int32_t id = 0;
  int32_t trackId = -1;  // -1 master
  int32_t type = 0;
  int32_t slot = 0;
  bool enabled = true;
  float params[9] = {0,0,0,0,0,0,0,0,1.0f};
};

struct TrackState {
  int32_t id = 0;
  int32_t slot = 0;
  int32_t type = 0;      // 0 audio, 1 midi, 2 drum
  int32_t instrument = 0;
  float volume = 0.8f;
  float pan = 0.0f;
  float send = 0.0f;
  int32_t sendBus = -1;
  bool mute = false, solo = false, armed = false, monitor = false;
  float color = 0.0f;
  float inst[32] = {0};
  int32_t samplerSample = -1;
  std::vector<std::pair<int32_t, int32_t>> zones; // pitch -> sampleId
  std::vector<std::pair<int32_t, int32_t>> drumMap; // pad -> sampleId
  std::vector<NoteEv> notes;
  std::vector<Clip> clips;
  std::vector<PatternStep> steps;
  int32_t stepCount = 16;
  std::vector<float> stepSwing;
};

struct Scene {
  double bpm = 140.0;
  int32_t tsNum = 4, tsDen = 4;
  bool loopEnabled = false;
  double loopStart = 0.0, loopEnd = 16.0;
  bool metronome = true;
  float metronomeGain = 0.4f;
  float swing = 0.0f;
  std::vector<TrackState> tracks;
  std::vector<FxDef> fx;         // master + per-track inserts
  std::vector<AutoLane> lanes;
  float masterVolume = 0.9f;
  float masterGain = 0.0f;

  TrackState* findTrack(int32_t id) {
    for (auto& t : tracks) if (t.id == id) return &t;
    return nullptr;
  }
  const TrackState* findTrack(int32_t id) const {
    for (auto& t : tracks) if (t.id == id) return &t;
    return nullptr;
  }
  Clip* findClip(int32_t id) {
    for (auto& t : tracks) for (auto& c : t.clips) if (c.id == id) return &c;
    return nullptr;
  }
  FxDef* findFx(int32_t id) {
    for (auto& f : fx) if (f.id == id) return &f;
    return nullptr;
  }
  AutoLane* findLane(int32_t id) {
    for (auto& l : lanes) if (l.id == id) return &l;
    return nullptr;
  }
  bool anySolo() const {
    for (auto& t : tracks) if (t.solo) return true;
    return false;
  }
};

} // namespace faliz
