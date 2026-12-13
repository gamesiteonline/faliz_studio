// FALIZ STUDIO — engine core: transport, sequencer, mixer, routing, recording.
#pragma once
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
#include <string>
#include <functional>
#include "scene.h"
#include "effects.h"
#include "instruments.h"
#include "wav.h"

namespace faliz {

struct ClipPlayState {
  int32_t clipId = -1;
  double posSec = 0.0;
  bool wasActive = false;
};

struct PendingOff { double beat = 0.0; int pitch = -1; };

struct TrackRuntime {
  Synthesizer synth;
  Sampler sampler;
  DrumKit drums;
  FxUnit fx[kMaxSlots];
  PeakMeter meter;
  float volGain = 0.8f;
  float panL = 0.707f, panR = 0.707f;
  float sendAmt = 0.0f;
  int sendBus = -1;
  int nextNoteHint = 0;
  ClipPlayState clips[64];
  float inst[32] = {0};
  float volTarget = 0.8f, panTarget = 0.0f, sendTarget = 0.0f;
  PendingOff offs[128];
  int offCount = 0;
};

class Engine {
 public:
  static Engine& instance();

  bool init(int sampleRate, int blockFrames);
  void shutdown();
  bool running() const { return running_; }
  int sampleRate() const { return sampleRate_; }
  int blockFrames() const { return blockFrames_; }

  // ---- editing (UI/MIDI thread) ----
  void edit(const std::function<void(Scene&)>& fn);
  Scene snapshot() const;
  int trackSlotOf(const Scene& s, int32_t trackId) const;
  void ensureTrackRuntime(const Scene& s);
  void prepareFxForScene();
  void sortScene();

  // ---- audio ----
  void process(float* outL, float* outR, int frames);
  void processBlock(float* outL, float* outR); // uses blockFrames_

  // ---- transport ----
  void play();
  void pause();
  void stopTransport();
  void seek(double beat);
  void setTempo(double bpm);
  double tempo() const;
  double positionBeats() const { return posBeats_.load(std::memory_order_relaxed); }
  double positionSeconds() const;
  bool playing() const { return playing_.load(std::memory_order_relaxed); }

  // ---- samples ----
  SampleLibrary samples;
  int32_t loadSample(const std::string& path);
  void freeSample(int32_t id);
  std::shared_ptr<Sample> getSample(int32_t id) { return samples.get(id); }

  // ---- metering ----
  float trackPeak(int32_t trackId, int ch) const;
  float masterPeak(int ch) const { return masterMeter_[ch].load(std::memory_order_relaxed); }
  float inputPeak() const { return inputPeak_.load(std::memory_order_relaxed); }

  // ---- recording ----
  bool startRecording(const std::string& path, int channels = 1, int bitDepth = 24);
  void stopRecording();
  bool recording() const { return recording_.load(std::memory_order_relaxed); }
  void pushInput(const float* interleaved, int frames, int channels);
  size_t recordedFrames() const { return recordFrames_.load(std::memory_order_relaxed); }

  // ---- offline render ----
  bool renderWav(const std::string& path, double startBeat, double endBeat, int outSampleRate,
                 int channels, int bitDepth, bool normalize, bool includeFx,
                 int32_t onlyTrackId, std::string* error);

  // ---- live note events from UI / MIDI ----
  void noteOn(int32_t trackId, int pitch, float velocity);
  void noteOff(int32_t trackId, int pitch);
  void panic();

  // ---- stats ----
  int xruns() const { return xruns_.load(); }
  int activeVoices() const { return voices_.load(); }
  int cpuPermille() const { return cpu_.load(); }
  void noteStreamStart();
  void noteStreamStop(int framesRendered, long long nanos);

  // MIDI input queue (filled by native MIDI parser thread)
  void pushMidiNote(int pitch, float vel);

 private:
  Engine() = default;
  ~Engine() = default;

  void publish();
  void freeRetired();
  void resetPlaybackState(const Scene& s, double beat);
  void applyAutomation(const Scene& s, double beat);
  void renderTrackRange(const Scene& s, int slot, const TrackState& t, float* l, float* r,
                        int frames, bool anySolo, double blockStartBeat, double secPerBeat);
  void scheduleTrackEvents(const Scene& s, const TrackState& t, int slot, double blockStart,
                           double blockEnd, double secPerBeat, int frames,
                           const int* eventOffset, const int* eventPitch, const float* eventVel,
                           const int32_t* eventTrackSlot, int eventCount, int slotFilter);
  void triggerNote(int slot, int pitch, float vel, const TrackState& t);

  std::mutex editMutex_;
  std::shared_ptr<Scene> scene_;
  std::atomic<Scene*> published_{nullptr};
  std::vector<Scene*> retired_;
  uint64_t blockCounter_ = 0;
  std::atomic<bool> fxBusy_[kMaxTracks];
  std::atomic<bool> masterFxBusy_{false};

  int sampleRate_ = 48000;
  int blockFrames_ = 256;
  bool running_ = false;

  TrackRuntime runtime_[kMaxTracks];
  bool runtimeReady_[kMaxTracks] = {false};

  std::atomic<bool> playing_{false};
  std::atomic<double> posBeats_{0.0};
  std::atomic<int> xruns_{0};
  std::atomic<int> voices_{0};
  std::atomic<int> cpu_{0};
  std::atomic<float> masterMeter_[2] = {{0.f}, {0.f}};

  // aux sends (master reverb + delay)
  FxUnit auxReverb_, auxDelay_;
  FxUnit masterFx_[kMaxSlots];
  alignas(16) float auxBufL_[2][4096] = {};
  alignas(16) float auxBufR_[2][4096] = {};

  // metronome
  int lastClickBeat_ = -1;
  Oscillator clickOsc_;

  // recording
  std::atomic<bool> recording_{false};
  WavStreamWriter writer_;
  std::thread writerThread_;
  std::mutex writerMutex_;
  std::vector<float> recordRing_;
  std::atomic<uint64_t> ringWrite_{0}, ringRead_{0};
  std::atomic<size_t> recordFrames_{0};
  std::atomic<float> inputPeak_{0};
  int recordChannels_ = 1;
  std::atomic<bool> writerRun_{false};

  // midi in
  std::mutex midiMutex_;
  struct MidiEv { int pitch; float vel; };
  std::vector<MidiEv> midiQueue_;

  double lastBeat_ = 0.0;
  long long lastCpuNanos_ = 0;

  alignas(16) float mixL_[4096], mixR_[4096], trackL_[4096], trackR_[4096];
  float clickEnv_ = 0.0f;
  const int maxProcessChunk_ = 1024;
};

} // namespace faliz
