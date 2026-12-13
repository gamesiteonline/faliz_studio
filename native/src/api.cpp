// FALIZ STUDIO — C ABI implementation bridging Dart FFI to the engine.
#include "faliz_engine.h"
#include "engine.h"
#include "audio_io.h"
#include <cstring>
#include <string>
#include <vector>
#include <cmath>

using namespace faliz;

namespace {
std::string gFilesDir;
thread_local char gErr[512];

int nextTrackId = 1;
int nextClipId = 1;
int nextNoteId = 1;
int nextFxId = 1;
int nextLaneId = 1;

Engine& eng() { return Engine::instance(); }

void setErr(const char* e) {
  std::snprintf(gErr, sizeof(gErr), "%s", e);
}

int findFreeSlot(const Scene& s) {
  bool used[kMaxTracks] = {false};
  for (auto& t : s.tracks) if (t.slot >= 0 && t.slot < kMaxTracks) used[t.slot] = true;
  for (int i = 0; i < kMaxTracks; ++i) if (!used[i]) return i;
  return -1;
}

TrackState* track(Scene& s, int32_t id) { return s.findTrack(id); }

int fxSize(int type) {
  switch (type) {
    case FALIZ_FX_EQ: return 7;
    case FALIZ_FX_COMPRESSOR: return 6;
    case FALIZ_FX_LIMITER: return 2;
    case FALIZ_FX_GATE: return 4;
    case FALIZ_FX_REVERB: return 6;
    case FALIZ_FX_DELAY: return 4;
    case FALIZ_FX_CHORUS: return 4;
    case FALIZ_FX_FLANGER: return 3;
    case FALIZ_FX_PHASER: return 4;
    case FALIZ_FX_DISTORTION: return 3;
    case FALIZ_FX_SATURATION: return 3;
    case FALIZ_FX_STEREO_WIDTH: return 2;
    case FALIZ_FX_TRANSIENT: return 2;
    case FALIZ_FX_DEESSER: return 3;
    case FALIZ_FX_TREMOLO: return 2;
    case FALIZ_FX_AUTOPAN: return 2;
    default: return 0;
  }
}

} // namespace

extern "C" {

// ---- lifecycle ----
FALIZ_API int32_t faliz_engine_create(int32_t sample_rate, int32_t block_frames) {
  if (sample_rate <= 0) sample_rate = 48000;
  if (block_frames <= 0) block_frames = 256;
  if (!eng().init(sample_rate, block_frames)) {
    setErr("engine init failed");
    return -1;
  }
  return 0;
}

FALIZ_API void faliz_engine_destroy(void) {
  audio::stop();
  eng().shutdown();
}

FALIZ_API int32_t faliz_start(void) {
  if (audio::running()) return 0;
  if (audio::start(eng().sampleRate(), eng().blockFrames()) != 0) {
    setErr("could not open audio output");
    return -1;
  }
  int actual = audio::outputSampleRate();
  if (actual > 0 && actual != eng().sampleRate()) {
    eng().init(actual, eng().blockFrames());
  }
  return 0;
}

FALIZ_API int32_t faliz_stop(void) {
  audio::stop();
  return 0;
}

FALIZ_API int32_t faliz_is_running(void) { return audio::running() ? 1 : 0; }
FALIZ_API int32_t faliz_sample_rate(void) { return audio::outputSampleRate() > 0 ? audio::outputSampleRate() : eng().sampleRate(); }
FALIZ_API int32_t faliz_block_frames(void) { return eng().blockFrames(); }

FALIZ_API void faliz_set_files_dir(const char* path) {
  gFilesDir = path ? path : "";
}

FALIZ_API const char* faliz_last_error(void) { return gErr[0] ? gErr : "ok"; }

// ---- transport ----
FALIZ_API void faliz_play(void) { eng().play(); }
FALIZ_API void faliz_pause(void) { eng().pause(); }
FALIZ_API void faliz_stop_transport(void) { eng().stopTransport(); }
FALIZ_API void faliz_seek(double beat) { eng().seek(beat); }
FALIZ_API double faliz_position_beats(void) { return eng().positionBeats(); }
FALIZ_API double faliz_position_seconds(void) { return eng().positionSeconds(); }
FALIZ_API int32_t faliz_is_playing(void) { return eng().playing() ? 1 : 0; }
FALIZ_API void faliz_set_tempo(double bpm) { eng().setTempo(bpm); }
FALIZ_API double faliz_tempo(void) { return eng().tempo(); }
FALIZ_API void faliz_set_time_signature(int32_t num, int32_t den) {
  eng().edit([num, den](Scene& s) { s.tsNum = num > 0 ? num : 4; s.tsDen = den > 0 ? den : 4; });
}
FALIZ_API void faliz_set_loop(int32_t enabled, double start, double end) {
  eng().edit([enabled, start, end](Scene& s) {
    s.loopEnabled = enabled != 0;
    s.loopStart = std::max(0.0, std::min(start, end));
    s.loopEnd = std::max(s.loopStart + 0.25, std::max(start, end));
  });
}
FALIZ_API void faliz_set_metronome(int32_t enabled, float gain) {
  eng().edit([enabled, gain](Scene& s) { s.metronome = enabled != 0; s.metronomeGain = gain; });
}
FALIZ_API void faliz_set_swing(float amount) {
  eng().edit([amount](Scene& s) { s.swing = clampf(amount, 0.f, 1.f); });
}

// ---- tracks ----
FALIZ_API int32_t faliz_track_add(int32_t type) {
  int32_t id = -1;
  eng().edit([&](Scene& s) {
    int slot = findFreeSlot(s);
    if (slot < 0) { setErr("track limit reached"); return; }
    TrackState t;
    t.id = nextTrackId++;
    t.slot = slot;
    t.type = type;
    t.instrument = (type == 1) ? 0 : (type == 0 ? 1 : 2);
    t.volume = 0.8f;
    t.inst[22] = 0.8f; t.inst[13] = 0.9f; t.inst[23] = 60.f; t.inst[11] = 0.004f;
    t.inst[12] = 0.35f; t.inst[14] = 0.25f;
    s.tracks.push_back(t);
    id = t.id;
  });
  return id;
}

FALIZ_API void faliz_track_remove(int32_t id) {
  eng().edit([id](Scene& s) {
    s.tracks.erase(std::remove_if(s.tracks.begin(), s.tracks.end(),
                                  [id](const TrackState& t) { return t.id == id; }),
                   s.tracks.end());
    s.fx.erase(std::remove_if(s.fx.begin(), s.fx.end(),
                              [id](const FxDef& f) { return f.trackId == id; }), s.fx.end());
    s.lanes.erase(std::remove_if(s.lanes.begin(), s.lanes.end(),
                                 [id](const AutoLane& l) { return l.trackId == id; }), s.lanes.end());
  });
}

FALIZ_API void faliz_track_set(int32_t id, int32_t param, double value) {
  eng().edit([id, param, value](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    switch (param) {
      case FALIZ_TRACK_VOLUME: t->volume = (float)clampd(value, 0.0, 1.5); break;
      case FALIZ_TRACK_PAN: t->pan = (float)clampd(value, -1.0, 1.0); break;
      case FALIZ_TRACK_MUTE: t->mute = value > 0.5; break;
      case FALIZ_TRACK_SOLO: t->solo = value > 0.5; break;
      case FALIZ_TRACK_INSTRUMENT: t->instrument = (int)value; break;
      case FALIZ_TRACK_COLOR: t->color = (float)value; break;
      case FALIZ_TRACK_ARMED: t->armed = value > 0.5; break;
      case FALIZ_TRACK_MONITOR: t->monitor = value > 0.5; break;
      case FALIZ_TRACK_SEND_AMOUNT: t->send = (float)clampd(value, 0.0, 1.0); break;
      case FALIZ_TRACK_SEND_BUS: t->sendBus = (int)value; break;
      default: break;
    }
  });
}

FALIZ_API double faliz_track_get(int32_t id, int32_t param) {
  Scene s = eng().snapshot();
  auto* t = s.findTrack(id);
  if (!t) return 0.0;
  switch (param) {
    case FALIZ_TRACK_VOLUME: return t->volume;
    case FALIZ_TRACK_PAN: return t->pan;
    case FALIZ_TRACK_MUTE: return t->mute ? 1 : 0;
    case FALIZ_TRACK_SOLO: return t->solo ? 1 : 0;
    case FALIZ_TRACK_INSTRUMENT: return t->instrument;
    case FALIZ_TRACK_COLOR: return t->color;
    case FALIZ_TRACK_ARMED: return t->armed ? 1 : 0;
    case FALIZ_TRACK_SEND_AMOUNT: return t->send;
    default: return 0;
  }
}

FALIZ_API int32_t faliz_track_count(void) { return (int32_t)eng().snapshot().tracks.size(); }
FALIZ_API int32_t faliz_track_id_at(int32_t index) {
  Scene s = eng().snapshot();
  if (index < 0 || index >= (int)s.tracks.size()) return -1;
  return s.tracks[index].id;
}
FALIZ_API float faliz_track_peak(int32_t id, int32_t ch) { return eng().trackPeak(id, ch); }
FALIZ_API float faliz_master_peak(int32_t ch) { return eng().masterPeak(ch == 0 ? 0 : 1); }
FALIZ_API void faliz_all_notes_off(void) { eng().panic(); }

// ---- notes ----
FALIZ_API void faliz_track_clear_notes(int32_t id) {
  eng().edit([id](Scene& s) { auto* t = track(s, id); if (t) t->notes.clear(); });
}
FALIZ_API int32_t faliz_note_add(int32_t id, int32_t clip, int32_t pitch, double start,
                                 double length, float velocity) {
  int32_t nid = nextNoteId++;
  eng().edit([&](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    NoteEv n;
    n.id = nid; n.clipId = clip; n.pitch = pitch;
    n.start = start; n.length = length; n.velocity = clampf(velocity, 0.01f, 1.0f);
    t->notes.push_back(n);
  });
  return nid;
}
FALIZ_API void faliz_note_remove(int32_t id, int32_t noteId) {
  eng().edit([id, noteId](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    t->notes.erase(std::remove_if(t->notes.begin(), t->notes.end(),
                                  [noteId](const NoteEv& n) { return n.id == noteId; }),
                   t->notes.end());
  });
}

// ---- patterns ----
FALIZ_API void faliz_pattern_set_steps(int32_t id, int32_t steps) {
  eng().edit([id, steps](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    t->stepCount = std::max(1, std::min(64, steps));
    t->steps.resize(t->stepCount);
    t->stepSwing.resize(t->stepCount, 0.0f);
  });
}
FALIZ_API void faliz_pattern_set_step(int32_t id, int32_t step, int32_t sample,
                                      float velocity, int32_t enabled) {
  eng().edit([id, step, sample, velocity, enabled](Scene& s) {
    auto* t = track(s, id);
    if (!t || step < 0) return;
    if (step >= (int)t->steps.size()) t->steps.resize(step + 1);
    if (t->stepCount < step + 1) t->stepCount = step + 1;
    t->steps[step].sampleIndex = sample;
    t->steps[step].drumPad = sample;
    t->steps[step].velocity = clampf(velocity, 0.01f, 1.0f);
    t->steps[step].on = enabled != 0;
  });
}
FALIZ_API void faliz_pattern_set_swing(int32_t id, int32_t step, float swing) {
  eng().edit([id, step, swing](Scene& s) {
    auto* t = track(s, id);
    if (!t || step < 0) return;
    if ((int)t->stepSwing.size() <= step) t->stepSwing.resize(step + 1, 0.0f);
    t->stepSwing[step] = clampf(swing, 0.f, 1.f);
  });
}

// ---- clips ----
FALIZ_API int32_t faliz_clip_add(int32_t id, int32_t type) {
  int32_t cid = nextClipId++;
  eng().edit([&](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    Clip c;
    c.id = cid; c.trackId = id; c.type = type;
    c.start = 0; c.length = 4;
    t->clips.push_back(c);
  });
  return cid;
}
FALIZ_API void faliz_clip_remove(int32_t clipId) {
  eng().edit([clipId](Scene& s) {
    for (auto& t : s.tracks)
      t.clips.erase(std::remove_if(t.clips.begin(), t.clips.end(),
                                   [clipId](const Clip& c) { return c.id == clipId; }),
                    t.clips.end());
  });
}
FALIZ_API void faliz_clip_set(int32_t clipId, int32_t param, double value) {
  eng().edit([clipId, param, value](Scene& s) {
    auto* c = s.findClip(clipId);
    if (!c) return;
    switch (param) {
      case 0: c->start = std::max(0.0, value); break;
      case 1: c->length = std::max(0.0625, value); break;
      case 2: c->offset = std::max(0.0, value); break;
      case 3: c->gainDb = clampd(value, -60.0, 24.0); break;
      case 4: c->fadeIn = std::max(0.0, value); break;
      case 5: c->fadeOut = std::max(0.0, value); break;
      case 6: c->stretch = clampd(value, 0.25, 4.0); break;
      case 7: c->pitch = clampd(value, -24.0, 24.0); break;
      case 8: c->reverse = value > 0.5; break;
      case 9: c->loop = value > 0.5; break;
      case 10: c->sampleId = (int32_t)value; break;
      case 11: c->patternId = (int32_t)value; break;
      case 12: c->selected = value > 0.5; break;
      default: break;
    }
  });
}
FALIZ_API double faliz_clip_get(int32_t clipId, int32_t param) {
  Scene s = eng().snapshot();
  auto* c = s.findClip(clipId);
  if (!c) return 0.0;
  switch (param) {
    case 0: return c->start;
    case 1: return c->length;
    case 2: return c->offset;
    case 6: return c->stretch;
    case 7: return c->pitch;
    default: return 0.0;
  }
}
FALIZ_API int32_t faliz_clip_load_audio(int32_t clipId, const char* wav_path) {
  int32_t sid = eng().loadSample(wav_path ? wav_path : "");
  if (sid < 0) { setErr("could not read WAV file"); return -1; }
  eng().edit([clipId, sid](Scene& s) {
    auto* c = s.findClip(clipId);
    if (c) c->sampleId = sid;
  });
  return sid;
}

// ---- samples ----
FALIZ_API int32_t faliz_sample_load(const char* path) {
  int32_t id = eng().loadSample(path ? path : "");
  if (id < 0) setErr("could not read WAV file");
  return id;
}
FALIZ_API int32_t faliz_sample_free(int32_t id) { eng().freeSample(id); return 0; }
FALIZ_API double faliz_sample_length_seconds(int32_t id) {
  auto s = eng().getSample(id);
  return s ? s->lengthSeconds() : 0.0;
}
FALIZ_API int32_t faliz_sampler_set_sample(int32_t id, int32_t sampleId) {
  eng().edit([id, sampleId](Scene& s) {
    auto* t = track(s, id);
    if (t) { t->samplerSample = sampleId; t->instrument = 1; }
  });
  return 0;
}
FALIZ_API int32_t faliz_sampler_set_zone(int32_t id, int32_t pitch, int32_t sampleId, float gain) {
  (void)gain;
  if (sampleId < 0) return -1;
  eng().edit([id, pitch, sampleId](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    for (auto& z : t->zones) if (z.first == pitch) { z.second = sampleId; return; }
    t->zones.push_back({pitch, sampleId});
  });
  return 0;
}
FALIZ_API int32_t faliz_drum_map(int32_t id, int32_t pad, int32_t sampleId, float gain) {
  (void)gain;
  if (sampleId < 0) return -1;
  eng().edit([id, pad, sampleId](Scene& s) {
    auto* t = track(s, id);
    if (!t) return;
    for (auto& d : t->drumMap) if (d.first == pad) { d.second = sampleId; return; }
    t->drumMap.push_back({pad, sampleId});
  });
  return 0;
}

// ---- instrument ----
FALIZ_API void faliz_instrument_set(int32_t id, int32_t param, double value) {
  eng().edit([id, param, value](Scene& s) {
    auto* t = track(s, id);
    if (!t || param < 0 || param >= 32) return;
    t->inst[param] = (float)value;
  });
}
FALIZ_API double faliz_instrument_get(int32_t id, int32_t param) {
  Scene s = eng().snapshot();
  auto* t = s.findTrack(id);
  if (!t || param < 0 || param >= 32) return 0.0;
  return t->inst[param];
}
FALIZ_API void faliz_preset_apply(int32_t id, const char* preset_name) {
  if (!preset_name) return;
  for (int i = 0; i < synthPresetCount(); ++i) {
    if (std::strcmp(preset_name, synthPresetName(i)) == 0) {
      eng().edit([id, i](Scene& s) {
        auto* t = track(s, id);
        if (!t) return;
        int32_t inst = t->instrument;
        applySynthPreset(i, t->inst, &inst);
        t->instrument = inst;
      });
      return;
    }
  }
  setErr("unknown preset");
}
FALIZ_API const char* faliz_preset_names(void) {
  static std::string names;
  if (names.empty()) {
    for (int i = 0; i < synthPresetCount(); ++i) {
      if (i) names += "\n";
      names += synthPresetName(i);
    }
  }
  return names.c_str();
}

// ---- live ----
FALIZ_API void faliz_note_on(int32_t id, int32_t pitch, float velocity) { eng().noteOn(id, pitch, velocity); }
FALIZ_API void faliz_note_off(int32_t id, int32_t pitch) { eng().noteOff(id, pitch); }
FALIZ_API void faliz_panic(void) { eng().panic(); }

// ---- effects ----
FALIZ_API int32_t faliz_fx_add(int32_t trackId, int32_t type) {
  int32_t fid = nextFxId++;
  eng().edit([&](Scene& s) {
    FxDef f;
    f.id = fid; f.trackId = trackId; f.type = type;
    int slot = 0;
    for (auto& e : s.fx) if (e.trackId == trackId) slot = std::max(slot, e.slot + 1);
    f.slot = std::min(slot, kMaxSlots - 1);
    // defaults per type
    switch (type) {
      case FALIZ_FX_EQ: f.params[0] = 0; f.params[1] = 120; f.params[2] = 0; f.params[3] = 1000; f.params[4] = 1; f.params[5] = 0; f.params[6] = 8000; break;
      case FALIZ_FX_COMPRESSOR: f.params[0] = -18; f.params[1] = 3; f.params[2] = 12; f.params[3] = 120; f.params[4] = 2; f.params[5] = 6; break;
      case FALIZ_FX_LIMITER: f.params[0] = -0.3f; f.params[1] = 80; break;
      case FALIZ_FX_GATE: f.params[0] = -45; f.params[1] = 2; f.params[2] = 30; f.params[3] = 120; break;
      case FALIZ_FX_REVERB: f.params[0] = 0.65f; f.params[1] = 0.5f; f.params[2] = 0.45f; f.params[3] = 20; f.params[4] = 1; f.params[5] = 6000; f.params[8] = 0.35f; break;
      case FALIZ_FX_DELAY: f.params[0] = 375; f.params[1] = 0.35f; f.params[2] = 0.3f; f.params[3] = 5000; f.params[8] = 0.3f; break;
      case FALIZ_FX_CHORUS: f.params[0] = 0.6f; f.params[1] = 0.4f; f.params[3] = 18; f.params[8] = 0.4f; break;
      case FALIZ_FX_FLANGER: f.params[0] = 0.25f; f.params[1] = 0.7f; f.params[2] = 0.4f; f.params[8] = 0.4f; break;
      case FALIZ_FX_PHASER: f.params[0] = 0.4f; f.params[1] = 0.6f; f.params[2] = 0.5f; f.params[3] = 4; f.params[8] = 0.4f; break;
      case FALIZ_FX_DISTORTION: f.params[0] = 12; f.params[1] = 4000; f.params[2] = -3; f.params[8] = 0.5f; break;
      case FALIZ_FX_SATURATION: f.params[0] = 6; f.params[1] = 9000; f.params[2] = 0; f.params[8] = 0.6f; break;
      case FALIZ_FX_STEREO_WIDTH: f.params[0] = 1.2f; f.params[1] = 120; f.params[8] = 1.0f; break;
      case FALIZ_FX_TRANSIENT: f.params[0] = 0.3f; f.params[1] = 0.0f; f.params[8] = 1.0f; break;
      case FALIZ_FX_DEESSER: f.params[0] = 6500; f.params[1] = -30; f.params[2] = 4; f.params[8] = 1.0f; break;
      case FALIZ_FX_TREMOLO: f.params[0] = 4; f.params[1] = 0.5f; f.params[8] = 1.0f; break;
      case FALIZ_FX_AUTOPAN: f.params[0] = 0.5f; f.params[1] = 0.7f; f.params[8] = 1.0f; break;
      default: break;
    }
    s.fx.push_back(f);
  });
  return fid;
}
FALIZ_API void faliz_fx_remove(int32_t fxId) {
  eng().edit([fxId](Scene& s) {
    s.fx.erase(std::remove_if(s.fx.begin(), s.fx.end(),
                              [fxId](const FxDef& f) { return f.id == fxId; }), s.fx.end());
  });
}
FALIZ_API void faliz_fx_set(int32_t fxId, int32_t param, double value) {
  eng().edit([fxId, param, value](Scene& s) {
    auto* f = s.findFx(fxId);
    if (!f || param < 0 || param >= 9) return;
    f->params[param] = (float)value;
  });
}
FALIZ_API void faliz_fx_enable(int32_t fxId, int32_t enabled) {
  eng().edit([fxId, enabled](Scene& s) {
    auto* f = s.findFx(fxId);
    if (f) f->enabled = enabled != 0;
  });
}
FALIZ_API void faliz_fx_set_slot(int32_t fxId, int32_t slot) {
  eng().edit([fxId, slot](Scene& s) {
    auto* f = s.findFx(fxId);
    if (f) f->slot = std::max(0, std::min(kMaxSlots - 1, slot));
  });
}
FALIZ_API void faliz_fx_move(int32_t fxId, int32_t newSlot) {
  eng().edit([fxId, newSlot](Scene& s) {
    auto* f = s.findFx(fxId);
    if (!f) return;
    for (auto& o : s.fx) {
      if (o.trackId == f->trackId && o.id != fxId && o.slot == newSlot) o.slot = f->slot;
    }
    f->slot = std::max(0, std::min(kMaxSlots - 1, newSlot));
  });
}

// ---- automation ----
FALIZ_API int32_t faliz_auto_lane_create(int32_t trackId, int32_t target, float minV, float maxV) {
  int32_t lid = nextLaneId++;
  eng().edit([&](Scene& s) {
    AutoLane l;
    l.id = lid; l.trackId = trackId; l.target = target; l.minV = minV; l.maxV = maxV;
    s.lanes.push_back(l);
  });
  return lid;
}
FALIZ_API void faliz_auto_clear(int32_t lane) {
  eng().edit([lane](Scene& s) {
    auto* l = s.findLane(lane);
    if (l) l->points.clear();
  });
}
FALIZ_API void faliz_auto_point_add(int32_t lane, double beat, float value) {
  eng().edit([lane, beat, value](Scene& s) {
    auto* l = s.findLane(lane);
    if (!l) return;
    l->points.push_back({beat, value});
  });
}
FALIZ_API void faliz_auto_enable(int32_t lane, int32_t enabled) {
  eng().edit([lane, enabled](Scene& s) {
    auto* l = s.findLane(lane);
    if (l) l->enabled = enabled != 0;
  });
}

// ---- master ----
FALIZ_API void faliz_master_set(int32_t param, double value) {
  eng().edit([param, value](Scene& s) {
    if (param == 0) s.masterVolume = (float)clampd(value, 0.0, 1.5);
    else if (param == 1) s.masterGain = (float)clampd(value, -24.0, 24.0);
  });
}
FALIZ_API double faliz_master_get(int32_t param) {
  Scene s = eng().snapshot();
  if (param == 0) return s.masterVolume;
  if (param == 1) return s.masterGain;
  return 0.0;
}
FALIZ_API float faliz_master_lufs_estimate(void) {
  float p = eng().masterPeak(0);
  float p2 = eng().masterPeak(1);
  float peak = std::max(p, p2);
  return peak <= 1e-5f ? -70.0f : (20.0f * std::log10(peak) - 3.0f);
}

// ---- recording ----
FALIZ_API int32_t faliz_record_start(const char* path) {
  if (!path) { setErr("no path"); return -1; }
  if (audio::inputStart(eng().sampleRate()) != 0) { setErr("microphone unavailable"); return -1; }
  if (!eng().startRecording(path, 1, 24)) { setErr("cannot create recording file"); return -1; }
  return 0;
}
FALIZ_API void faliz_record_stop(void) {
  eng().stopRecording();
  audio::stopInput();
}
FALIZ_API int32_t faliz_record_active(void) { return eng().recording() ? 1 : 0; }
FALIZ_API float faliz_input_peak(void) { return eng().inputPeak(); }

// ---- render ----
FALIZ_API int32_t faliz_render_wav(const char* out, double start, double end, int32_t sr,
                                   int32_t channels, int32_t bits, int32_t normalize,
                                   int32_t includeFx) {
  bool wasRunning = audio::running();
  if (wasRunning) audio::stop();
  std::string err;
  bool ok = eng().renderWav(out ? out : "", start, end, sr, channels, bits, normalize != 0,
                            includeFx != 0, -1, &err);
  if (!ok) setErr(err.c_str());
  if (wasRunning) audio::start(eng().sampleRate(), eng().blockFrames());
  return ok ? 0 : -1;
}
FALIZ_API int32_t faliz_render_stem(const char* out, int32_t trackId, double start, double end,
                                    int32_t sr, int32_t channels, int32_t bits,
                                    int32_t normalize) {
  bool wasRunning = audio::running();
  if (wasRunning) audio::stop();
  std::string err;
  bool ok = eng().renderWav(out ? out : "", start, end, sr, channels, bits, normalize != 0, true,
                            trackId, &err);
  if (!ok) setErr(err.c_str());
  if (wasRunning) audio::start(eng().sampleRate(), eng().blockFrames());
  return ok ? 0 : -1;
}

// ---- diagnostics ----
FALIZ_API int32_t faliz_stat(int32_t which) {
  switch (which) {
    case 0: return eng().xruns();
    case 1: return eng().activeVoices();
    case 2: return eng().cpuPermille();
    case 3: return faliz_sample_rate();
    case 4: return faliz_block_frames();
    case 5: return audio::usingAaudio() ? 1 : 0;
    default: return 0;
  }
}
FALIZ_API int32_t faliz_midi_in_note(int32_t* pitch, float* velocity) { (void)pitch; (void)velocity; return 0; }

} // extern "C"
