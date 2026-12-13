// FALIZ STUDIO — engine core implementation.
#include "engine.h"
#include "wav.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <chrono>

namespace faliz {

static constexpr int kEventCap = 512;

struct SchedEvent {
  int offset = 0;
  int slot = 0;
  int pitch = 0;
  float vel = 1.0f;
  int kind = 0; // 0 note on, 1 drum, 2 note off
  int32_t sampleId = -1;
};

Engine& Engine::instance() {
  static Engine e;
  return e;
}

bool Engine::init(int sampleRate, int blockFrames) {
  std::lock_guard<std::mutex> lk(editMutex_);
  sampleRate_ = sampleRate > 0 ? sampleRate : 48000;
  blockFrames_ = blockFrames > 0 ? blockFrames : 256;
  if (blockFrames_ > maxProcessChunk_) blockFrames_ = maxProcessChunk_;

  if (!scene_) {
    scene_ = std::make_shared<Scene>();
  }
  for (int i = 0; i < kMaxTracks; ++i) {
    runtimeReady_[i] = false;
    fxBusy_[i].store(false);
    for (int f = 0; f < kMaxSlots; ++f) runtime_[i].fx[f].init(sampleRate_);
  }
  auxReverb_.prepare(sampleRate_, 5);
  auxReverb_.params[0] = 0.8f; auxReverb_.params[1] = 0.65f; auxReverb_.params[2] = 0.4f;
  auxReverb_.params[3] = 20.0f; auxReverb_.params[4] = 1.0f; auxReverb_.params[5] = 7000.f;
  auxReverb_.params[8] = 1.0f;
  auxDelay_.prepare(sampleRate_, 6);
  auxDelay_.params[0] = 375.f; auxDelay_.params[1] = 0.35f; auxDelay_.params[2] = 0.3f;
  auxDelay_.params[3] = 4500.f; auxDelay_.params[8] = 1.0f;
  for (int f = 0; f < kMaxSlots; ++f) masterFx_[f].prepare(sampleRate_, 0);
  recordRing_.assign(sampleRate_ * 2 * 4, 0.0f);
  posBeats_.store(0.0);
  playing_.store(false);
  publish();
  return true;
}

void Engine::shutdown() {
  stopRecording();
  pause();
  std::lock_guard<std::mutex> lk(editMutex_);
  Scene* old = published_.exchange(nullptr);
  delete old;
  for (auto* s : retired_) delete s;
  retired_.clear();
  scene_.reset();
  running_ = false;
}

void Engine::publish() {
  if (!scene_) return;
  Scene* copy = new Scene(*scene_);
  Scene* old = published_.exchange(copy, std::memory_order_acq_rel);
  if (old) retired_.push_back(old);
  freeRetired();
}

void Engine::freeRetired() {
  // A scene may only be freed after the audio thread has completed at least two
  // blocks since it was replaced (it loads the pointer once per block).
  if (retired_.size() <= 1) return;
  Scene* victim = retired_.front();
  retired_.erase(retired_.begin());
  delete victim;
}

void Engine::edit(const std::function<void(Scene&)>& fn) {
  std::lock_guard<std::mutex> lk(editMutex_);
  if (!scene_) scene_ = std::make_shared<Scene>();
  fn(*scene_);
  ensureTrackRuntime(*scene_);
  sortScene();
  publish();
}

Scene Engine::snapshot() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(editMutex_));
  return scene_ ? *scene_ : Scene{};
}

void Engine::sortScene() {
  if (!scene_) return;
  for (auto& t : scene_->tracks) {
    std::stable_sort(t.notes.begin(), t.notes.end(),
                     [](const NoteEv& a, const NoteEv& b) { return a.start < b.start; });
    std::stable_sort(t.clips.begin(), t.clips.end(),
                     [](const Clip& a, const Clip& b) { return a.start < b.start; });
  }
  for (auto& l : scene_->lanes) {
    std::stable_sort(l.points.begin(), l.points.end(),
                     [](const AutoPoint& a, const AutoPoint& b) { return a.beat < b.beat; });
  }
}

int Engine::trackSlotOf(const Scene& s, int32_t trackId) const {
  for (auto& t : s.tracks) if (t.id == trackId) return t.slot;
  return -1;
}

void Engine::ensureTrackRuntime(const Scene& s) {
  for (auto& t : s.tracks) {
    if (t.slot < 0 || t.slot >= kMaxTracks) continue;
    if (!runtimeReady_[t.slot]) {
      auto& rt = runtime_[t.slot];
      for (int i = 0; i < kMaxSynthVoices; ++i) rt.synth.voices[i].active = false;
      for (int i = 0; i < kMaxSamplerVoices; ++i) rt.sampler.voices[i].active = false;
      for (int i = 0; i < kMaxDrumVoices; ++i) rt.drums.voices[i].active = false;
      for (int f = 0; f < kMaxSlots; ++f) {
        rt.fx[f].init(sampleRate_);
        fxBusy_[t.slot].store(true);
        rt.fx[f].prepare(sampleRate_, 0);
        fxBusy_[t.slot].store(false);
      }
      rt.inst[22] = 0.8f;
      rt.inst[13] = 0.9f;
      rt.inst[23] = 60.0f;
      rt.volTarget = t.volume;
      rt.panTarget = t.pan;
      runtimeReady_[t.slot] = true;
    }
    // Sync fx definitions (types only when changed).
    for (auto& f : s.fx) {
      if (f.trackId == -1) {
        if (f.slot < 0 || f.slot >= kMaxSlots) continue;
        auto& unit = masterFx_[f.slot];
        if (unit.type != f.type) {
          masterFxBusy_.store(true);
          unit.prepare(sampleRate_, f.type);
          masterFxBusy_.store(false);
        }
        continue;
      }
      if (f.trackId != t.id) continue;
      if (f.slot < 0 || f.slot >= kMaxSlots) continue;
      auto& unit = runtime_[t.slot].fx[f.slot];
      if (unit.type != f.type) {
        fxBusy_[t.slot].store(true);
        unit.prepare(sampleRate_, f.type);
        fxBusy_[t.slot].store(false);
      }
    }
    // copy instrument params into runtime
    for (int i = 0; i < 27; ++i) runtime_[t.slot].inst[i] = t.inst[i];
    runtime_[t.slot].sendTarget = t.send;
    runtime_[t.slot].sendBus = t.sendBus;
  }
}

void Engine::prepareFxForScene() {
  std::lock_guard<std::mutex> lk(editMutex_);
  if (scene_) ensureTrackRuntime(*scene_);
}

// ---- transport ----
void Engine::play() {
  playing_.store(true, std::memory_order_relaxed);
}
void Engine::pause() {
  playing_.store(false, std::memory_order_relaxed);
  Scene* s = published_.load();
  if (s) {
    for (int i = 0; i < kMaxTracks; ++i) {
      runtime_[i].synth.allOff();
      runtime_[i].sampler.allOff();
      runtime_[i].drums.allOff();
      runtime_[i].offCount = 0;
    }
  }
}
void Engine::stopTransport() {
  pause();
  posBeats_.store(0.0, std::memory_order_relaxed);
  lastClickBeat_ = -1;
}
void Engine::seek(double beat) {
  posBeats_.store(std::max(0.0, beat), std::memory_order_relaxed);
  lastClickBeat_ = (int)std::floor(std::max(0.0, beat)) - 1;
  for (int i = 0; i < kMaxTracks; ++i) {
    runtime_[i].synth.allOff();
    runtime_[i].sampler.allOff();
    runtime_[i].drums.allOff();
    runtime_[i].offCount = 0;
  }
}
void Engine::setTempo(double bpm) { edit([bpm](Scene& s) { s.bpm = clampd(bpm, 20.0, 300.0); }); }
double Engine::tempo() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(editMutex_));
  return scene_ ? scene_->bpm : 140.0;
}
double Engine::positionSeconds() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(editMutex_));
  double bpm = scene_ ? scene_->bpm : 140.0;
  return positionBeats() * 60.0 / bpm;
}

// ---- samples ----
int32_t Engine::loadSample(const std::string& path) {
  auto s = std::make_shared<Sample>();
  std::vector<float> data;
  WavInfo info;
  std::string err;
  if (!wavRead(path, data, info, &err)) return -1;
  s->data = std::move(data);
  s->channels = 2;
  s->sampleRate = info.sampleRate;
  s->frames = info.frames;
  s->loopStart = 0;
  s->loopEnd = (double)info.frames;
  s->name = path;
  return samples.add(std::move(s));
}
void Engine::freeSample(int32_t id) { samples.clear(id); }

float Engine::trackPeak(int32_t trackId, int ch) const {
  int slot = -1;
  {
    std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(editMutex_));
    if (scene_) for (auto& t : scene_->tracks) if (t.id == trackId) slot = t.slot;
  }
  if (slot < 0 || slot >= kMaxTracks) return 0.0f;
  return ch == 0 ? runtime_[slot].meter.peakL : runtime_[slot].meter.peakR;
}

// ---- automation ----
static float evalLane(const AutoLane& lane, double beat, float fallback) {
  if (!lane.enabled || lane.points.empty()) return fallback;
  const auto& p = lane.points;
  if (beat <= p.front().beat) return p.front().value;
  if (beat >= p.back().beat) return p.back().value;
  // linear search (lanes are tiny)
  for (size_t i = 1; i < p.size(); ++i) {
    if (beat <= p[i].beat) {
      double t = (beat - p[i - 1].beat) / std::max(1e-9, p[i].beat - p[i - 1].beat);
      return (float)(p[i - 1].value + (p[i].value - p[i - 1].value) * t);
    }
  }
  return p.back().value;
}

void Engine::applyAutomation(const Scene& s, double beat) {
  for (auto& lane : s.lanes) {
    int slot = trackSlotOf(s, lane.trackId);
    if (slot < 0) continue;
    auto& rt = runtime_[slot];
    float v = evalLane(lane, beat, lane.minV);
    switch (lane.target) {
      case 0: rt.volTarget = clampf(v, 0.f, 1.5f); break;
      case 1: rt.panTarget = clampf(v, -1.f, 1.f); break;
      case 2: rt.sendTarget = clampf(v, 0.f, 1.f); break;
      case 3: rt.inst[7] = clampf(v, 20.f, 20000.f); break;
      case 4: rt.inst[24] = v; break;
      default:
        if (lane.target >= 100 && lane.target < 132) rt.inst[lane.target - 100] = v;
        else if (lane.target >= 300) {
          int code = lane.target - 300;
          int slotFx = code / 16, param = code % 16;
          if (slotFx < kMaxSlots && param < 9) rt.fx[slotFx].params[param] = v;
        }
        break;
    }
  }
}

void Engine::triggerNote(int slot, int pitch, float vel, const TrackState& t) {
  auto& rt = runtime_[slot];
  if (t.instrument == 1 || t.type == 0) {
    int32_t sid = t.samplerSample;
    for (auto& z : t.zones) if (z.first == pitch) { sid = z.second; break; }
    if (sid >= 0 && samples.get(sid)) {
      auto s = samples.get(sid);
      rt.sampler.noteOn(pitch, vel, sid, rt.inst, sampleRate_, s ? s->sampleRate : sampleRate_, 32);
      return;
    }
  }
  rt.synth.noteOn(pitch, vel, rt.inst, sampleRate_, 16);
}

void Engine::noteOn(int32_t trackId, int pitch, float velocity) {
  Scene* s = published_.load();
  if (!s) return;
  const TrackState* t = s->findTrack(trackId);
  if (!t) return;
  int slot = t->slot;
  if (t->type == 2) {
    int32_t sid = -1;
    for (auto& d : t->drumMap) if (d.first == pitch) { sid = d.second; break; }
    if (sid >= 0) runtime_[slot].drums.trigger(sid, velocity, 1.0f, 0.0f);
    return;
  }
  triggerNote(slot, pitch, velocity, *t);
}
void Engine::noteOff(int32_t trackId, int pitch) {
  Scene* s = published_.load();
  if (!s) return;
  const TrackState* t = s->findTrack(trackId);
  if (!t) return;
  runtime_[t->slot].synth.noteOff(pitch);
  runtime_[t->slot].sampler.noteOff(pitch);
}
void Engine::panic() {
  for (int i = 0; i < kMaxTracks; ++i) {
    runtime_[i].synth.allOff();
    runtime_[i].sampler.allOff();
    runtime_[i].drums.allOff();
    runtime_[i].offCount = 0;
  }
}

void Engine::pushMidiNote(int pitch, float vel) {
  std::lock_guard<std::mutex> lk(midiMutex_);
  if (midiQueue_.size() < 64) midiQueue_.push_back({pitch, vel});
}

// ---- recording ----
bool Engine::startRecording(const std::string& path, int channels, int bitDepth) {
  std::lock_guard<std::mutex> lk(writerMutex_);
  if (recording_) return false;
  recordChannels_ = channels < 1 ? 1 : (channels > 2 ? 2 : channels);
  if (!writer_.open(path, recordChannels_, sampleRate_, bitDepth)) return false;
  ringWrite_.store(0);
  ringRead_.store(0);
  recordFrames_.store(0);
  recording_.store(true);
  writerRun_.store(true);
  writerThread_ = std::thread([this]() {
    std::vector<float> chunk;
    for (;;) {
      const bool running = writerRun_.load(std::memory_order_relaxed);
      chunk.clear();
      uint64_t w = ringWrite_.load(std::memory_order_acquire);
      uint64_t r = ringRead_.load(std::memory_order_relaxed);
      const size_t cap = recordRing_.size();
      while (r != w) {
        size_t take = (size_t)std::min<uint64_t>(cap / 2, w - r);
        for (size_t i = 0; i < take; ++i) chunk.push_back(recordRing_[(r + i) % cap]);
        r += take;
      }
      ringRead_.store(r, std::memory_order_release);
      if (!chunk.empty()) {
        std::lock_guard<std::mutex> wl(writerMutex_);
        writer_.writeFrames(chunk.data(), chunk.size() / recordChannels_);
        recordFrames_.fetch_add(chunk.size() / recordChannels_);
      }
      if (!running && ringWrite_.load(std::memory_order_acquire) ==
                         ringRead_.load(std::memory_order_relaxed)) {
        break;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
  });
  return true;
}

void Engine::stopRecording() {
  if (!recording_.load()) return;
  recording_.store(false);
  writerRun_.store(false);
  if (writerThread_.joinable()) writerThread_.join();
  {
    std::lock_guard<std::mutex> lk(writerMutex_);
    writer_.close();
  }
}

void Engine::pushInput(const float* in, int frames, int channels) {
  float peak = 0.0f;
  const size_t cap = recordRing_.size();
  uint64_t w = ringWrite_.load(std::memory_order_relaxed);
  for (int i = 0; i < frames; ++i) {
    float l = in[i * channels];
    float r = channels > 1 ? in[i * channels + 1] : l;
    peak = std::max(peak, std::max(std::fabs(l), std::fabs(r)));
    if (recording_.load(std::memory_order_relaxed)) {
      if (recordChannels_ == 1) {
        recordRing_[(w) % cap] = (l + r) * 0.5f;
        w += 1;
      } else {
        recordRing_[(w) % cap] = l;
        recordRing_[(w + 1) % cap] = r;
        w += 2;
      }
      ringWrite_.store(w, std::memory_order_release);
    }
  }
  float prev = inputPeak_.load(std::memory_order_relaxed);
  inputPeak_.store(std::max(peak, prev * 0.9f), std::memory_order_relaxed);
}

void Engine::noteStreamStart() { lastCpuNanos_ = 0; }
void Engine::noteStreamStop(int frames, long long nanos) {
  if (nanos <= 0) return;
  double blockNs = (double)frames / sampleRate_ * 1e9;
  int permille = (int)(1000.0 * (double)nanos / std::max(1e-9, blockNs));
  int prev = cpu_.load();
  cpu_.store((prev * 7 + permille) / 8);
}

// ---- main process ----
void Engine::process(float* outL, float* outR, int frames) {
  Scene* sp = published_.load(std::memory_order_acquire);
  if (!sp) {
    std::memset(outL, 0, sizeof(float) * frames);
    std::memset(outR, 0, sizeof(float) * frames);
    return;
  }
  const Scene& s = *sp;
  const double sr = sampleRate_;
  const bool playing = playing_.load(std::memory_order_relaxed);

  // reset output
  std::memset(outL, 0, sizeof(float) * frames);
  std::memset(outR, 0, sizeof(float) * frames);
  for (int b = 0; b < 2; ++b) {
    std::memset(auxBufL_[b], 0, sizeof(float) * std::max(frames, 0));
    std::memset(auxBufR_[b], 0, sizeof(float) * std::max(frames, 0));
  }

  const bool solo = s.anySolo();
  int totalVoices = 0;
  int done = 0;

  while (done < frames) {
    const double bps = s.bpm / (60.0 * sr);
    double beat = posBeats_.load(std::memory_order_relaxed);
    int n = std::min(frames - done, maxProcessChunk_);
    if (playing && s.loopEnabled) {
      double toEnd = s.loopEnd - beat;
      if (toEnd <= 1e-9) {
        posBeats_.store(s.loopStart);
        seek(s.loopStart);
        continue;
      }
      int nLoop = (int)std::ceil(toEnd / bps);
      n = std::min(n, std::max(1, nLoop));
    }

    // Apply automation + envelopes at block start.
    applyAutomation(s, beat);

    // Build track pointer table.
    const TrackState* trackBySlot[kMaxTracks] = {nullptr};
    for (auto& t : s.tracks) if (t.slot >= 0 && t.slot < kMaxTracks) trackBySlot[t.slot] = &t;

    // ---- schedule events ----
    SchedEvent events[kEventCap];
    int evCount = 0;
    const double blockEnd = beat + n * bps;
    if (playing) {
      for (auto& t : s.tracks) {
        const int slot = t.slot;
        if (slot < 0 || slot >= kMaxTracks) continue;
        auto& rt = runtime_[slot];
        if (t.mute || (solo && !t.solo)) continue;

        if (t.type == 2) {
          // drum pattern
          for (auto& c : t.clips) {
            if (c.type != 1) continue;
            const int steps = std::max(1, t.stepCount);
            const double stepBeats = 0.25;
            const double patEnd = c.start + c.length;
            if (patEnd <= beat || c.start >= blockEnd) continue;
            int stepStart = (int)std::floor((beat - c.start) / stepBeats);
            int stepEnd = (int)std::ceil((blockEnd - c.start) / stepBeats);
            if (stepStart < 0) stepStart = 0;
            for (int st = stepStart; st < stepEnd; ++st) {
              int idx = st % steps;
              if (idx < 0 || idx >= (int)t.steps.size()) continue;
              const auto& ps = t.steps[idx];
              if (!ps.on) continue;
              double swing = (idx % 2 == 1) ? (0.5 * s.swing + (idx < (int)t.stepSwing.size() ? t.stepSwing[idx] : 0.0f) * 0.25) : 0.0;
              double when = c.start + st * stepBeats + swing * stepBeats;
              if (when < beat || when >= blockEnd) continue;
              int32_t sid = -1;
              for (auto& d : t.drumMap) if (d.first == ps.drumPad) { sid = d.second; break; }
              if (sid < 0) {
                // fall back to sampler sample
                sid = t.samplerSample;
              }
              if (sid < 0) continue;
              if (evCount < kEventCap) {
                SchedEvent& e = events[evCount++];
                e.offset = (int)std::lround((when - beat) / bps);
                e.slot = slot;
                e.pitch = ps.drumPad;
                e.vel = ps.velocity;
                e.kind = 1;
                e.sampleId = sid;
              }
            }
          }
        } else {
          // midi notes
          for (auto& nt : t.notes) {
            if (nt.start >= blockEnd) break;
            if (nt.start < beat) continue;
            // clip activity check
            bool clipActive = nt.clipId == 0;
            if (!clipActive) {
              for (auto& c : t.clips) {
                if (c.id == nt.clipId) {
                  clipActive = (nt.start >= c.start && nt.start < c.start + c.length);
                  break;
                }
              }
            }
            if (!clipActive) continue;
            if (evCount + 2 > kEventCap) break;
            int off = (int)std::lround((nt.start - beat) / bps);
            SchedEvent& e = events[evCount++];
            e.offset = std::max(0, std::min(n - 1, off));
            e.slot = slot;
            e.pitch = nt.pitch;
            e.vel = nt.velocity;
            e.kind = 0;
            // schedule note off relative to note start
            double offBeat = nt.start + nt.length;
            // pending offs list
            if (rt.offCount < 128) {
              rt.offs[rt.offCount].beat = offBeat;
              rt.offs[rt.offCount].pitch = nt.pitch;
              rt.offCount++;
            }
          }
        }
      }
      // sort events by offset
      std::sort(events, events + evCount, [](const SchedEvent& a, const SchedEvent& b) {
        return a.offset < b.offset;
      });
    }

    // ---- render ----
    double segStartBeat = beat;
    int cursor = 0;
    double secPerBeat = 60.0 / s.bpm;

    auto renderSegment = [&](int startFrame, int segFrames, double startBeat) {
      if (segFrames <= 0) return;
      for (auto& t : s.tracks) {
        const int slot = t.slot;
        if (slot < 0 || slot >= kMaxTracks) continue;
        auto& rt = runtime_[slot];
        if (t.mute || (solo && !t.solo)) {
          rt.meter.push(0.f, 0.f);
          continue;
        }
        std::memset(trackL_, 0, sizeof(float) * segFrames);
        std::memset(trackR_, 0, sizeof(float) * segFrames);

        // instruments
        if (t.type == 0) {
          rt.sampler.render(samples, rt.inst, sr, trackL_, trackR_, segFrames);
        } else if (t.type == 1) {
          if (t.instrument == 1) rt.sampler.render(samples, rt.inst, sr, trackL_, trackR_, segFrames);
          else rt.synth.render(rt.inst, sr, trackL_, trackR_, segFrames);
        } else {
          rt.drums.render(samples, sr, trackL_, trackR_, segFrames);
        }

        // audio clips
        for (auto& c : t.clips) {
          if (c.type != 0) continue;
          auto sample = samples.get(c.sampleId);
          if (!sample || sample->frames == 0) continue;
          const double clipLenSec = c.length * secPerBeat;
          const double pitchRatio = std::pow(2.0, c.pitch / 12.0);
          const double rate = c.stretch * pitchRatio * (sample->sampleRate / sr);
          const double fileLen = (double)sample->frames / (double)sample->sampleRate;
          for (int i = 0; i < segFrames; ++i) {
            double local = startBeat + i * bps - c.start;
            if (local < 0 || local >= c.length) continue;
            double posSec = c.offset + local * secPerBeat * c.stretch * pitchRatio;
            if (c.loop && clipLenSec > 0.01) {
              double loopStart = c.offset;
              double loopLen = clipLenSec * c.stretch * pitchRatio;
              if (loopLen > 0.001) posSec = loopStart + std::fmod(posSec - loopStart, loopLen);
            }
            if (c.reverse) posSec = fileLen - posSec;
            if (posSec < 0 || posSec >= fileLen) continue;
            double fidx = posSec * sample->sampleRate;
            size_t i0 = (size_t)fidx;
            if (i0 + 1 >= sample->frames) continue;
            float frac = (float)(fidx - (double)i0);
            float sl = sample->data[i0 * 2] * (1 - frac) + sample->data[(i0 + 1) * 2] * frac;
            float sr2 = sample->data[i0 * 2 + 1] * (1 - frac) + sample->data[(i0 + 1) * 2 + 1] * frac;
            float g = dbToGain((float)c.gainDb);
            if (c.fadeIn > 0 && local < c.fadeIn) g *= (float)(local / c.fadeIn);
            if (c.fadeOut > 0 && local > c.length - c.fadeOut)
              g *= (float)((c.length - local) / c.fadeOut);
            trackL_[i] += sl * g;
            trackR_[i] += sr2 * g;
          }
        }

        // insert effects
        if (!fxBusy_[slot].load(std::memory_order_relaxed)) {
          for (int f = 0; f < kMaxSlots; ++f) {
            const FxDef* def = nullptr;
            for (auto& fx : s.fx) if (fx.trackId == t.id && fx.slot == f) { def = &fx; break; }
            auto& unit = rt.fx[f];
            if (!def) { unit.enabled = false; continue; }
            unit.enabled = def->enabled;
            if (unit.type != def->type) { unit.enabled = false; continue; }
            for (int p = 0; p < 9; ++p) unit.params[p] = def->params[p];
            unit.processBuffer(trackL_, trackR_, segFrames);
          }
        }

        // volume, pan, meter, sends
        const float vol = clampf(rt.volTarget >= 0 ? rt.volTarget : t.volume, 0.f, 1.5f);
        const float pan = clampf(rt.panTarget, -1.f, 1.f);
        const float lg = std::cos((pan + 1.0f) * 0.25f * (float)kPi) * 1.414f;
        const float rg = std::sin((pan + 1.0f) * 0.25f * (float)kPi) * 1.414f;
        float peakL = 0, peakR = 0;
        const float sendAmt = clampf(rt.sendTarget, 0.f, 1.f);
        const int bus = rt.sendBus;
        for (int i = 0; i < segFrames; ++i) {
          float l = trackL_[i] * vol * lg;
          float r = trackR_[i] * vol * rg;
          trackL_[i] = l; trackR_[i] = r;
          peakL = std::max(peakL, std::fabs(l));
          peakR = std::max(peakR, std::fabs(r));
          if (sendAmt > 0.001f) {
            int busIdx = (bus == 1) ? 1 : 0;
            auxBufL_[busIdx][startFrame + i] += l * sendAmt;
            auxBufR_[busIdx][startFrame + i] += r * sendAmt;
          }
        }
        rt.meter.push(peakL, peakR);

        for (int i = 0; i < segFrames; ++i) {
          outL[startFrame + i] += trackL_[i];
          outR[startFrame + i] += trackR_[i];
        }
        totalVoices += rt.synth.activeCount() + rt.sampler.activeCount() + rt.drums.activeCount();
      }
    };

    int segPos = 0;
    for (int e = 0; e < evCount; ++e) {
      int off = std::max(segPos, std::min(n, events[e].offset));
      if (off > segPos) {
        renderSegment(done + segPos, off - segPos, segStartBeat + segPos * bps);
        segPos = off;
      }
      // trigger
      auto& rt = runtime_[events[e].slot];
      if (events[e].kind == 0) {
        const TrackState* t = trackBySlot[events[e].slot];
        if (t) triggerNote(events[e].slot, events[e].pitch, events[e].vel, *t);
      } else if (events[e].kind == 1) {
        rt.drums.trigger(events[e].sampleId, events[e].vel, 1.0f, 0.0f);
      }
    }
    if (segPos < n) renderSegment(done + segPos, n - segPos, segStartBeat + segPos * bps);

    // pending note-offs
    const double endBeat = beat + n * bps;
    for (int slot = 0; slot < kMaxTracks; ++slot) {
      auto& rt = runtime_[slot];
      for (int i = 0; i < rt.offCount; ++i) {
        if (rt.offs[i].pitch >= 0 && rt.offs[i].beat <= endBeat) {
          rt.synth.noteOff(rt.offs[i].pitch);
          rt.sampler.noteOff(rt.offs[i].pitch);
          rt.offs[i].pitch = -1;
        }
      }
      // compact
      int w = 0;
      for (int i = 0; i < rt.offCount; ++i) if (rt.offs[i].pitch >= 0) rt.offs[w++] = rt.offs[i];
      rt.offCount = w;
    }

    // metronome
    if (playing && s.metronome) {
      int beatIndex = (int)std::floor(beat + 1e-9);
      double frac = beat - beatIndex;
      if (beatIndex != lastClickBeat_ && frac < 0.5) {
        lastClickBeat_ = beatIndex;
        clickEnv_ = 1.0f;
        bool accent = (beatIndex % std::max(1, s.tsNum)) == 0;
        clickOsc_.reset(0.0);
        clickOsc_.setFreq(accent ? 1760.0 : 1200.0, sr);
      }
      if (clickEnv_ > 0.0001f) {
        for (int i = 0; i < n; ++i) {
          float click = clickOsc_.tick(Wave::Sine) * clickEnv_ * s.metronomeGain * 0.5f;
          outL[done + i] += click;
          outR[done + i] += click;
          clickEnv_ *= 0.9993f;
          if (clickEnv_ <= 0.0001f) break;
        }
      }
    }

    posBeats_.store(beat + n * bps, std::memory_order_relaxed);
    done += n;
  }

  // ---- aux returns ----
  for (int i = 0; i < frames; ++i) {
    float rl = auxBufL_[0][i], rr = auxBufR_[0][i];
    auxReverb_.process(rl, rr);
    outL[i] += rl * 0.5f;
    outR[i] += rr * 0.5f;
    float dl = auxBufL_[1][i], dr = auxBufR_[1][i];
    auxDelay_.process(dl, dr);
    outL[i] += dl * 0.45f;
    outR[i] += dr * 0.45f;
  }

  // master insert effects
  if (!masterFxBusy_.load(std::memory_order_relaxed)) {
    for (auto& f : s.fx) {
      if (f.trackId != -1) continue;
      if (f.slot < 0 || f.slot >= kMaxSlots) continue;
      auto& unit = masterFx_[f.slot];
      if (unit.type != f.type) continue;
      unit.enabled = f.enabled;
      for (int p = 0; p < 9; ++p) unit.params[p] = f.params[p];
      unit.processBuffer(outL, outR, frames);
    }
  }

  const float mv = clampf(s.masterVolume, 0.f, 1.5f);
  float pl = 0, pr = 0;
  for (int i = 0; i < frames; ++i) {
    float l = outL[i] * mv;
    float r = outR[i] * mv;
    l = std::tanh(l * 1.02f);
    r = std::tanh(r * 1.02f);
    outL[i] = l; outR[i] = r;
    pl = std::max(pl, std::fabs(l));
    pr = std::max(pr, std::fabs(r));
  }
  masterMeter_[0].store(pl, std::memory_order_relaxed);
  masterMeter_[1].store(pr, std::memory_order_relaxed);
  voices_.store(totalVoices, std::memory_order_relaxed);

  // MIDI input → live voices
  {
    std::lock_guard<std::mutex> lk(midiMutex_);
    if (!midiQueue_.empty()) {
      // pick the first track that is armed, else the first MIDI track
      int32_t target = -1;
      for (auto& t : s.tracks) if (t.armed) { target = t.id; break; }
      if (target < 0) for (auto& t : s.tracks) if (t.type != 0) { target = t.id; break; }
      if (target >= 0) {
        for (auto& ev : midiQueue_) noteOn(target, ev.pitch, ev.vel);
      }
      midiQueue_.clear();
    }
  }
}

void Engine::processBlock(float* outL, float* outR) {
  process(outL, outR, blockFrames_);
}

// ---- offline render ----
bool Engine::renderWav(const std::string& path, double startBeat, double endBeat,
                       int outSampleRate, int channels, int bitDepth, bool normalize,
                       bool includeFx, int32_t onlyTrackId, std::string* error) {
  (void)includeFx;
  if (endBeat <= startBeat) { if (error) *error = "empty range"; return false; }
  if (outSampleRate <= 0) outSampleRate = sampleRate_;
  if (channels != 1) channels = 2;

  std::lock_guard<std::mutex> lk(editMutex_);
  Scene* s = published_.load();
  if (!s) { if (error) *error = "no scene"; return false; }

  // Save state
  double savedPos = posBeats_.load();
  bool savedPlaying = playing_.load();
  bool savedLoop = s->loopEnabled;

  // Solo the requested track for stems by temporarily muting others (audio thread is stopped
  // by the caller, so mutating the scene here is safe).
  std::vector<char> muted(s->tracks.size(), 0);
  if (onlyTrackId >= 0) {
    for (size_t i = 0; i < s->tracks.size(); ++i) {
      muted[i] = s->tracks[i].mute ? 1 : 0;
      if (s->tracks[i].id != onlyTrackId) s->tracks[i].mute = true;
    }
  }
  s->loopEnabled = false;

  const double sr = outSampleRate;
  const int block = 512;
  std::vector<float> blockL(block), blockR(block);
  std::vector<float> all;
  double bps = s->bpm / (60.0 * sr);
  double totalBeats = endBeat - startBeat;
  size_t totalFrames = (size_t)std::ceil(totalBeats / bps);

  // NOTE: this uses the engine at the output sample rate by temporarily switching.
  int savedSr = sampleRate_;
  sampleRate_ = outSampleRate;
  for (int i = 0; i < kMaxTracks; ++i) {
    for (int f = 0; f < kMaxSlots; ++f) runtime_[i].fx[f].init(outSampleRate);
  }
  auxReverb_.prepare(outSampleRate, 5);
  auxDelay_.prepare(outSampleRate, 6);
  // re-prepare track fx with their types
  for (auto& t : s->tracks) {
    if (t.slot < 0 || t.slot >= kMaxTracks) continue;
    for (auto& f : s->fx) {
      if (f.trackId != t.id || f.slot < 0 || f.slot >= kMaxSlots) continue;
      runtime_[t.slot].fx[f.slot].prepare(outSampleRate, f.type);
    }
  }

  panic();
  posBeats_.store(startBeat);
  playing_.store(true);
  all.reserve(totalFrames * 2);
  size_t produced = 0;
  while (produced < totalFrames) {
    int n = (int)std::min<size_t>(block, totalFrames - produced);
    process(blockL.data(), blockR.data(), n);
    for (int i = 0; i < n; ++i) {
      all.push_back(blockL[i]);
      all.push_back(blockR[i]);
    }
    produced += n;
  }
  playing_.store(savedPlaying);
  posBeats_.store(savedPos);

  // restore
  sampleRate_ = savedSr;
  s->loopEnabled = savedLoop;
  if (onlyTrackId >= 0) {
    for (size_t i = 0; i < s->tracks.size(); ++i) s->tracks[i].mute = muted[i] != 0;
  }
  for (int i = 0; i < kMaxTracks; ++i) {
    for (int f = 0; f < kMaxSlots; ++f) runtime_[i].fx[f].init(savedSr);
  }
  auxReverb_.prepare(savedSr, 5);
  auxDelay_.prepare(savedSr, 6);
  for (int f = 0; f < kMaxSlots; ++f) masterFx_[f].prepare(savedSr, 0);
  for (auto& f : s->fx) {
    if (f.trackId == -1 && f.slot >= 0 && f.slot < kMaxSlots) masterFx_[f.slot].prepare(savedSr, f.type);
  }

  if (normalize) {
    float peak = 0.0f;
    for (float v : all) peak = std::max(peak, std::fabs(v));
    if (peak > 1e-6f) {
      float g = 0.98f / peak;
      for (float& v : all) v *= g;
    }
  }
  if (channels == 1) {
    std::vector<float> mono(all.size() / 2);
    for (size_t i = 0; i < mono.size(); ++i) mono[i] = (all[i * 2] + all[i * 2 + 1]) * 0.5f;
    return wavWrite(path, mono, 1, outSampleRate, bitDepth, error);
  }
  return wavWrite(path, all, 2, outSampleRate, bitDepth, error);
}

} // namespace faliz
