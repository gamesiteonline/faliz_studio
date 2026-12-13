/*
 * FALIZ STUDIO — native audio engine, C ABI.
 * Copyright (c) 2026 Fahad Mohamed / GameSiteOnline. All rights reserved.
 *
 * The ABI is intentionally flat, numeric and allocation-free on the audio thread.
 * Dart talks to it through dart:ffi. All functions are safe to call from the UI
 * thread; structural changes are published to the render thread as an immutable
 * scene snapshot.
 */
#ifndef FALIZ_ENGINE_H
#define FALIZ_ENGINE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FALIZ_API __attribute__((visibility("default")))

/* ---- enums (kept stable, mirrored in Dart) ---- */
enum FalizTrackType { FALIZ_TRACK_AUDIO = 0, FALIZ_TRACK_MIDI = 1, FALIZ_TRACK_DRUM = 2 };
enum FalizInstrument { FALIZ_INST_SYNTH = 0, FALIZ_INST_SAMPLER = 1, FALIZ_INST_DRUMKIT = 2 };
enum FalizClipType { FALIZ_CLIP_AUDIO = 0, FALIZ_CLIP_PATTERN = 1, FALIZ_CLIP_MIDI = 2 };
enum FalizFxType {
  FALIZ_FX_NONE = 0,
  FALIZ_FX_EQ = 1,
  FALIZ_FX_COMPRESSOR = 2,
  FALIZ_FX_LIMITER = 3,
  FALIZ_FX_GATE = 4,
  FALIZ_FX_REVERB = 5,
  FALIZ_FX_DELAY = 6,
  FALIZ_FX_CHORUS = 7,
  FALIZ_FX_FLANGER = 8,
  FALIZ_FX_PHASER = 9,
  FALIZ_FX_DISTORTION = 10,
  FALIZ_FX_SATURATION = 11,
  FALIZ_FX_STEREO_WIDTH = 12,
  FALIZ_FX_TRANSIENT = 13,
  FALIZ_FX_DEESSER = 14,
  FALIZ_FX_TREMOLO = 15,
  FALIZ_FX_AUTOPAN = 16
};

/* track parameters for faliz_track_set */
enum FalizTrackParam {
  FALIZ_TRACK_VOLUME = 0,
  FALIZ_TRACK_PAN = 1,
  FALIZ_TRACK_MUTE = 2,
  FALIZ_TRACK_SOLO = 3,
  FALIZ_TRACK_INSTRUMENT = 4,
  FALIZ_TRACK_COLOR = 5,
  FALIZ_TRACK_ARMED = 6,
  FALIZ_TRACK_MONITOR = 7,
  FALIZ_TRACK_SEND_AMOUNT = 8,
  FALIZ_TRACK_SEND_BUS = 9
};

/* instrument parameters, shared by synth + sampler */
enum FalizInstParam {
  FALIZ_INST_OSC1_WAVE = 0,
  FALIZ_INST_OSC2_WAVE = 1,
  FALIZ_INST_OSC2_DETUNE = 2,
  FALIZ_INST_OSC2_LEVEL = 3,
  FALIZ_INST_UNISON = 4,
  FALIZ_INST_DETUNE = 5,
  FALIZ_INST_PORTA = 6,
  FALIZ_INST_FILTER_CUTOFF = 7,
  FALIZ_INST_FILTER_RESO = 8,
  FALIZ_INST_FILTER_TYPE = 9,
  FALIZ_INST_FILTER_ENV = 10,
  FALIZ_INST_AMP_ATTACK = 11,
  FALIZ_INST_AMP_DECAY = 12,
  FALIZ_INST_AMP_SUSTAIN = 13,
  FALIZ_INST_AMP_RELEASE = 14,
  FALIZ_INST_FILTER_ATTACK = 15,
  FALIZ_INST_FILTER_DECAY = 16,
  FALIZ_INST_FILTER_SUSTAIN = 17,
  FALIZ_INST_FILTER_RELEASE = 18,
  FALIZ_INST_LFO_RATE = 19,
  FALIZ_INST_LFO_DEPTH = 20,
  FALIZ_INST_LFO_TARGET = 21,
  FALIZ_INST_VOLUME = 22,
  FALIZ_INST_ROOT_NOTE = 23,
  FALIZ_INST_PITCH = 24,
  FALIZ_INST_LOOP = 25,
  FALIZ_INST_VOICE_LIMIT = 26
};

enum FalizFxParam { FALIZ_FX_P0 = 0, FALIZ_FX_P1 = 1, FALIZ_FX_P2 = 2,
                     FALIZ_FX_P3 = 3, FALIZ_FX_P4 = 4, FALIZ_FX_P5 = 5,
                     FALIZ_FX_P6 = 6, FALIZ_FX_P7 = 7, FALIZ_FX_MIX = 8 };

/* ---- lifecycle ---- */
FALIZ_API int32_t faliz_engine_create(int32_t sample_rate, int32_t block_frames);
FALIZ_API void faliz_engine_destroy(void);
FALIZ_API int32_t faliz_start(void);
FALIZ_API int32_t faliz_stop(void);
FALIZ_API int32_t faliz_is_running(void);
FALIZ_API int32_t faliz_sample_rate(void);
FALIZ_API int32_t faliz_block_frames(void);
FALIZ_API void faliz_set_files_dir(const char* path);
FALIZ_API const char* faliz_last_error(void);

/* ---- transport ---- */
FALIZ_API void faliz_play(void);
FALIZ_API void faliz_pause(void);
FALIZ_API void faliz_stop_transport(void);
FALIZ_API void faliz_seek(double beat);
FALIZ_API double faliz_position_beats(void);
FALIZ_API double faliz_position_seconds(void);
FALIZ_API int32_t faliz_is_playing(void);
FALIZ_API void faliz_set_tempo(double bpm);
FALIZ_API double faliz_tempo(void);
FALIZ_API void faliz_set_time_signature(int32_t numerator, int32_t denominator);
FALIZ_API void faliz_set_loop(int32_t enabled, double start_beat, double end_beat);
FALIZ_API void faliz_set_metronome(int32_t enabled, float gain);
FALIZ_API void faliz_set_swing(float amount);

/* ---- tracks ---- */
FALIZ_API int32_t faliz_track_add(int32_t type);
FALIZ_API void faliz_track_remove(int32_t track_id);
FALIZ_API void faliz_track_set(int32_t track_id, int32_t param, double value);
FALIZ_API double faliz_track_get(int32_t track_id, int32_t param);
FALIZ_API int32_t faliz_track_count(void);
FALIZ_API int32_t faliz_track_id_at(int32_t index);
FALIZ_API float faliz_track_peak(int32_t track_id, int32_t channel);
FALIZ_API float faliz_master_peak(int32_t channel);
FALIZ_API void faliz_all_notes_off(void);

/* ---- notes (piano roll / MIDI clips) ---- */
FALIZ_API void faliz_track_clear_notes(int32_t track_id);
FALIZ_API int32_t faliz_note_add(int32_t track_id, int32_t clip_id, int32_t pitch,
                                 double start_beat, double length_beats, float velocity);
FALIZ_API void faliz_note_remove(int32_t track_id, int32_t note_id);

/* ---- drum patterns ---- */
FALIZ_API void faliz_pattern_set_steps(int32_t track_id, int32_t steps);
FALIZ_API void faliz_pattern_set_step(int32_t track_id, int32_t step, int32_t sample_index,
                                      float velocity, int32_t enabled);
FALIZ_API void faliz_pattern_set_swing(int32_t track_id, int32_t step, float swing);

/* ---- clips ---- */
FALIZ_API int32_t faliz_clip_add(int32_t track_id, int32_t type);
FALIZ_API void faliz_clip_remove(int32_t clip_id);
FALIZ_API void faliz_clip_set(int32_t clip_id, int32_t param, double value);
FALIZ_API double faliz_clip_get(int32_t clip_id, int32_t param);
FALIZ_API int32_t faliz_clip_load_audio(int32_t clip_id, const char* wav_path);

/* ---- samples ---- */
FALIZ_API int32_t faliz_sample_load(const char* wav_path); /* returns sample id or -1 */
FALIZ_API int32_t faliz_sample_free(int32_t sample_id);
FALIZ_API double faliz_sample_length_seconds(int32_t sample_id);
FALIZ_API int32_t faliz_sampler_set_sample(int32_t track_id, int32_t sample_id);
FALIZ_API int32_t faliz_sampler_set_zone(int32_t track_id, int32_t pitch, int32_t sample_id,
                                          float gain);
FALIZ_API int32_t faliz_drum_map(int32_t track_id, int32_t pad, int32_t sample_id, float gain);

/* ---- instrument ---- */
FALIZ_API void faliz_instrument_set(int32_t track_id, int32_t param, double value);
FALIZ_API double faliz_instrument_get(int32_t track_id, int32_t param);
FALIZ_API void faliz_preset_apply(int32_t track_id, const char* preset_name);
FALIZ_API const char* faliz_preset_names(void); /* newline separated */

/* ---- live performance ---- */
FALIZ_API void faliz_note_on(int32_t track_id, int32_t pitch, float velocity);
FALIZ_API void faliz_note_off(int32_t track_id, int32_t pitch);
FALIZ_API void faliz_panic(void);

/* ---- effects ---- */
FALIZ_API int32_t faliz_fx_add(int32_t track_id, int32_t type); /* track_id -1 == master */
FALIZ_API void faliz_fx_remove(int32_t fx_id);
FALIZ_API void faliz_fx_set(int32_t fx_id, int32_t param, double value);
FALIZ_API void faliz_fx_enable(int32_t fx_id, int32_t enabled);
FALIZ_API void faliz_fx_set_slot(int32_t fx_id, int32_t slot);
FALIZ_API void faliz_fx_move(int32_t fx_id, int32_t new_slot);

/* ---- automation ---- */
FALIZ_API int32_t faliz_auto_lane_create(int32_t track_id, int32_t target_param,
                                          float min_value, float max_value);
FALIZ_API void faliz_auto_clear(int32_t lane_id);
FALIZ_API void faliz_auto_point_add(int32_t lane_id, double beat, float value);
FALIZ_API void faliz_auto_enable(int32_t lane_id, int32_t enabled);

/* ---- master bus ---- */
FALIZ_API void faliz_master_set(int32_t param, double value);
FALIZ_API double faliz_master_get(int32_t param);
FALIZ_API float faliz_master_lufs_estimate(void);

/* ---- recording ---- */
FALIZ_API int32_t faliz_record_start(const char* wav_path);
FALIZ_API void faliz_record_stop(void);
FALIZ_API int32_t faliz_record_active(void);
FALIZ_API float faliz_input_peak(void);

/* ---- offline render ---- */
FALIZ_API int32_t faliz_render_wav(const char* out_path, double start_beat, double end_beat,
                                   int32_t sample_rate, int32_t channels, int32_t bit_depth,
                                   int32_t normalize, int32_t include_fx);
FALIZ_API int32_t faliz_render_stem(const char* out_path, int32_t track_id, double start_beat,
                                    double end_beat, int32_t sample_rate, int32_t channels,
                                    int32_t bit_depth, int32_t normalize);

/* ---- diagnostics ---- */
FALIZ_API int32_t faliz_stat(int32_t which); /* 0 xruns, 1 voices, 2 cpu_permille, 3 buffer */
FALIZ_API int32_t faliz_midi_in_note(int32_t* pitch, float* velocity); /* poll */

#ifdef __cplusplus
}
#endif
#endif /* FALIZ_ENGINE_H */
