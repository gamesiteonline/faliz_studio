// FALIZ STUDIO — Dart FFI bindings for the native audio engine (C ABI).
// Copyright (c) 2026 Fahad Mohamed / GameSiteOnline. All rights reserved.
//
// The engine lives in libfaliz_engine.so. Every function here is safe to call
// from the UI isolate; the audio render thread only ever sees immutable scene
// snapshots published through the C ABI.

import 'dart:ffi';

import 'package:ffi/ffi.dart';

// ---------------------------------------------------------------------------
// Enums mirrored from native/include/faliz_engine.h
// ---------------------------------------------------------------------------

enum FalizTrackType { audio, midi, drum }

enum FalizInstrument { synth, sampler, drumkit }

enum FalizClipType { audio, pattern, midi }

enum FalizFx {
  none,
  eq,
  compressor,
  limiter,
  gate,
  reverb,
  delay,
  chorus,
  flanger,
  phaser,
  distortion,
  saturation,
  stereoWidth,
  transient,
  deesser,
  tremolo,
  autopan,
}

/// Track parameter ids (FALIZ_TRACK_*).
class TrackParam {
  static const int volume = 0;
  static const int pan = 1;
  static const int mute = 2;
  static const int solo = 3;
  static const int instrument = 4;
  static const int color = 5;
  static const int armed = 6;
  static const int monitor = 7;
  static const int sendAmount = 8;
  static const int sendBus = 9;
}

/// Instrument parameter ids (FALIZ_INST_*).
class InstParam {
  static const int osc1Wave = 0;
  static const int osc2Wave = 1;
  static const int osc2Detune = 2;
  static const int osc2Level = 3;
  static const int unison = 4;
  static const int detune = 5;
  static const int porta = 6;
  static const int filterCutoff = 7;
  static const int filterReso = 8;
  static const int filterType = 9;
  static const int filterEnv = 10;
  static const int ampAttack = 11;
  static const int ampDecay = 12;
  static const int ampSustain = 13;
  static const int ampRelease = 14;
  static const int filterAttack = 15;
  static const int filterDecay = 16;
  static const int filterSustain = 17;
  static const int filterRelease = 18;
  static const int lfoRate = 19;
  static const int lfoDepth = 20;
  static const int lfoTarget = 21;
  static const int volume = 22;
  static const int rootNote = 23;
  static const int pitch = 24;
  static const int loop = 25;
  static const int voiceLimit = 26;
}

/// FX parameter ids (FALIZ_FX_P0..P7, plus mix).
class FxParam {
  static const int p0 = 0;
  static const int p1 = 1;
  static const int p2 = 2;
  static const int p3 = 3;
  static const int p4 = 4;
  static const int p5 = 5;
  static const int p6 = 6;
  static const int p7 = 7;
  static const int mix = 8;
}

/// Master bus parameter ids.
class MasterParam {
  static const int volume = 0;
  static const int limiter = 1;
  static const int limiterCeiling = 2;
  static const int eqLow = 3;
  static const int eqMid = 4;
  static const int eqHigh = 5;
  static const int width = 6;
}

// ---------------------------------------------------------------------------
// FFI bindings
// ---------------------------------------------------------------------------

class FalizEngine {
  FalizEngine._(this._lib);

  static FalizEngine? _instance;

  /// Opens the native library. Throws if the .so cannot be loaded.
  static FalizEngine open() {
    final existing = _instance;
    if (existing != null) return existing;
    final lib = DynamicLibrary.open('libfaliz_engine.so');
    return _instance = FalizEngine._(lib);
  }

  final DynamicLibrary _lib;

  // ---- lifecycle ----
  late final int Function(int sampleRate, int blockFrames) create =
      _lib.lookupFunction<Int32 Function(Int32, Int32), int Function(int, int)>(
          'faliz_engine_create');
  late final void Function() destroy = _lib
      .lookupFunction<Void Function(), void Function()>('faliz_engine_destroy');
  late final int Function() start =
      _lib.lookupFunction<Int32 Function(), int Function()>('faliz_start');
  late final int Function() stop =
      _lib.lookupFunction<Int32 Function(), int Function()>('faliz_stop');
  late final int Function() isRunning =
      _lib.lookupFunction<Int32 Function(), int Function()>('faliz_is_running');
  late final int Function() sampleRate = _lib
      .lookupFunction<Int32 Function(), int Function()>('faliz_sample_rate');
  late final int Function() blockFrames = _lib
      .lookupFunction<Int32 Function(), int Function()>('faliz_block_frames');
  late final void Function(Pointer<Utf8>) setFilesDir = _lib.lookupFunction<
      Void Function(Pointer<Utf8>), void Function(Pointer<Utf8>)>(
      'faliz_set_files_dir');
  String get lastError {
    final f = _lib.lookupFunction<Pointer<Utf8> Function(),
        Pointer<Utf8> Function()>('faliz_last_error');
    final p = f();
    return p == nullptr ? '' : p.toDartString();
  }

  // ---- transport ----
  late final void Function() play =
      _lib.lookupFunction<Void Function(), void Function()>('faliz_play');
  late final void Function() pause =
      _lib.lookupFunction<Void Function(), void Function()>('faliz_pause');
  late final void Function() stopTransport = _lib
      .lookupFunction<Void Function(), void Function()>('faliz_stop_transport');
  late final void Function(double) seek = _lib.lookupFunction<
      Void Function(Double), void Function(double)>('faliz_seek');
  late final double Function() positionBeats = _lib.lookupFunction<
      Double Function(), double Function()>('faliz_position_beats');
  late final double Function() positionSeconds = _lib.lookupFunction<
      Double Function(), double Function()>('faliz_position_seconds');
  late final int Function() isPlaying =
      _lib.lookupFunction<Int32 Function(), int Function()>('faliz_is_playing');
  late final void Function(double) setTempo = _lib.lookupFunction<
      Void Function(Double), void Function(double)>('faliz_set_tempo');
  late final double Function() tempo =
      _lib.lookupFunction<Double Function(), double Function()>('faliz_tempo');
  late final void Function(int, int) setTimeSignature = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_set_time_signature');
  late final void Function(int, double, double) setLoop = _lib.lookupFunction<
      Void Function(Int32, Double, Double),
      void Function(int, double, double)>('faliz_set_loop');
  late final void Function(int, double) setMetronome = _lib.lookupFunction<
      Void Function(Int32, Float),
      void Function(int, double)>('faliz_set_metronome');
  late final void Function(double) setSwing = _lib.lookupFunction<
      Void Function(Float), void Function(double)>('faliz_set_swing');

  // ---- tracks ----
  late final int Function(int) trackAdd =
      _lib.lookupFunction<Int32 Function(Int32), int Function(int)>(
          'faliz_track_add');
  late final void Function(int) trackRemove =
      _lib.lookupFunction<Void Function(Int32), void Function(int)>(
          'faliz_track_remove');
  late final void Function(int, int, double) trackSet = _lib.lookupFunction<
      Void Function(Int32, Int32, Double),
      void Function(int, int, double)>('faliz_track_set');
  late final double Function(int, int) trackGet = _lib.lookupFunction<
      Double Function(Int32, Int32),
      double Function(int, int)>('faliz_track_get');
  late final int Function() trackCount = _lib
      .lookupFunction<Int32 Function(), int Function()>('faliz_track_count');
  late final int Function(int) trackIdAt =
      _lib.lookupFunction<Int32 Function(Int32), int Function(int)>(
          'faliz_track_id_at');
  late final double Function(int, int) trackPeak = _lib.lookupFunction<
      Float Function(Int32, Int32),
      double Function(int, int)>('faliz_track_peak');
  late final double Function(int) masterPeak = _lib.lookupFunction<
      Float Function(Int32), double Function(int)>('faliz_master_peak');
  late final void Function() allNotesOff =
      _lib.lookupFunction<Void Function(), void Function()>('faliz_all_notes_off');

  // ---- notes ----
  late final void Function(int) trackClearNotes = _lib.lookupFunction<
      Void Function(Int32), void Function(int)>('faliz_track_clear_notes');
  late final int Function(int, int, int, double, double, double) noteAdd =
      _lib.lookupFunction<
          Int32 Function(Int32, Int32, Int32, Double, Double, Float),
          int Function(
              int, int, int, double, double, double)>('faliz_note_add');
  late final void Function(int, int) noteRemove = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_note_remove');

  // ---- drum patterns ----
  late final void Function(int, int) patternSetSteps = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_pattern_set_steps');
  late final void Function(int, int, int, double, int) patternSetStep =
      _lib.lookupFunction<
          Void Function(Int32, Int32, Int32, Float, Int32),
          void Function(int, int, int, double, int)>('faliz_pattern_set_step');
  late final void Function(int, int, double) patternSetSwing = _lib
      .lookupFunction<Void Function(Int32, Int32, Float),
          void Function(int, int, double)>('faliz_pattern_set_swing');

  // ---- clips ----
  late final int Function(int, int) clipAdd = _lib.lookupFunction<
      Int32 Function(Int32, Int32),
      int Function(int, int)>('faliz_clip_add');
  late final void Function(int) clipRemove = _lib.lookupFunction<
      Void Function(Int32), void Function(int)>('faliz_clip_remove');
  late final void Function(int, int, double) clipSet = _lib.lookupFunction<
      Void Function(Int32, Int32, Double),
      void Function(int, int, double)>('faliz_clip_set');
  late final double Function(int, int) clipGet = _lib.lookupFunction<
      Double Function(Int32, Int32),
      double Function(int, int)>('faliz_clip_get');
  late final int Function(int, Pointer<Utf8>) clipLoadAudio =
      _lib.lookupFunction<Int32 Function(Int32, Pointer<Utf8>),
          int Function(int, Pointer<Utf8>)>('faliz_clip_load_audio');

  // ---- samples ----
  late final int Function(Pointer<Utf8>) sampleLoad = _lib.lookupFunction<
      Int32 Function(Pointer<Utf8>),
      int Function(Pointer<Utf8>)>('faliz_sample_load');
  late final int Function(int) sampleFree = _lib.lookupFunction<
      Int32 Function(Int32), int Function(int)>('faliz_sample_free');
  late final double Function(int) sampleLengthSeconds = _lib.lookupFunction<
      Double Function(Int32),
      double Function(int)>('faliz_sample_length_seconds');
  late final int Function(int, int) samplerSetSample = _lib.lookupFunction<
      Int32 Function(Int32, Int32),
      int Function(int, int)>('faliz_sampler_set_sample');
  late final int Function(int, int, int, double) samplerSetZone =
      _lib.lookupFunction<
          Int32 Function(Int32, Int32, Int32, Float),
          int Function(int, int, int, double)>('faliz_sampler_set_zone');
  late final int Function(int, int, int, double) drumMap =
      _lib.lookupFunction<
          Int32 Function(Int32, Int32, Int32, Float),
          int Function(int, int, int, double)>('faliz_drum_map');

  // ---- instrument ----
  late final void Function(int, int, double) instrumentSet = _lib.lookupFunction<
      Void Function(Int32, Int32, Double),
      void Function(int, int, double)>('faliz_instrument_set');
  late final double Function(int, int) instrumentGet = _lib.lookupFunction<
      Double Function(Int32, Int32),
      double Function(int, int)>('faliz_instrument_get');
  late final void Function(int, Pointer<Utf8>) presetApply = _lib.lookupFunction<
      Void Function(Int32, Pointer<Utf8>),
      void Function(int, Pointer<Utf8>)>('faliz_preset_apply');
  String get presetNames {
    final f = _lib.lookupFunction<Pointer<Utf8> Function(),
        Pointer<Utf8> Function()>('faliz_preset_names');
    final p = f();
    return p == nullptr ? '' : p.toDartString();
  }

  // ---- live performance ----
  late final void Function(int, int, double) noteOn = _lib.lookupFunction<
      Void Function(Int32, Int32, Float),
      void Function(int, int, double)>('faliz_note_on');
  late final void Function(int, int) noteOff = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_note_off');
  late final void Function() panic =
      _lib.lookupFunction<Void Function(), void Function()>('faliz_panic');

  // ---- effects ----
  late final int Function(int, int) fxAdd = _lib.lookupFunction<
      Int32 Function(Int32, Int32),
      int Function(int, int)>('faliz_fx_add');
  late final void Function(int) fxRemove = _lib.lookupFunction<
      Void Function(Int32), void Function(int)>('faliz_fx_remove');
  late final void Function(int, int, double) fxSet = _lib.lookupFunction<
      Void Function(Int32, Int32, Double),
      void Function(int, int, double)>('faliz_fx_set');
  late final void Function(int, int) fxEnable = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_fx_enable');
  late final void Function(int, int) fxSetSlot = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_fx_set_slot');
  late final void Function(int, int) fxMove = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_fx_move');

  // ---- automation ----
  late final int Function(int, int, double, double) autoLaneCreate =
      _lib.lookupFunction<
          Int32 Function(Int32, Int32, Float, Float),
          int Function(int, int, double, double)>('faliz_auto_lane_create');
  late final void Function(int) autoClear = _lib.lookupFunction<
      Void Function(Int32), void Function(int)>('faliz_auto_clear');
  late final void Function(int, double, double) autoPointAdd =
      _lib.lookupFunction<Void Function(Int32, Double, Float),
          void Function(int, double, double)>('faliz_auto_point_add');
  late final void Function(int, int) autoEnable = _lib.lookupFunction<
      Void Function(Int32, Int32),
      void Function(int, int)>('faliz_auto_enable');

  // ---- master ----
  late final void Function(int, double) masterSet = _lib.lookupFunction<
      Void Function(Int32, Double),
      void Function(int, double)>('faliz_master_set');
  late final double Function(int) masterGet = _lib.lookupFunction<
      Double Function(Int32),
      double Function(int)>('faliz_master_get');
  late final double Function() masterLufs = _lib.lookupFunction<
      Float Function(), double Function()>('faliz_master_lufs_estimate');

  // ---- recording ----
  late final int Function(Pointer<Utf8>) recordStart = _lib.lookupFunction<
      Int32 Function(Pointer<Utf8>),
      int Function(Pointer<Utf8>)>('faliz_record_start');
  late final void Function() recordStop = _lib
      .lookupFunction<Void Function(), void Function()>('faliz_record_stop');
  late final int Function() recordActive = _lib.lookupFunction<
      Int32 Function(), int Function()>('faliz_record_active');
  late final double Function() inputPeak = _lib.lookupFunction<
      Float Function(), double Function()>('faliz_input_peak');

  // ---- offline render ----
  late final int Function(Pointer<Utf8>, double, double, int, int, int, int, int)
      renderWav = _lib.lookupFunction<
          Int32 Function(Pointer<Utf8>, Double, Double, Int32, Int32, Int32,
              Int32, Int32),
          int Function(Pointer<Utf8>, double, double, int, int, int, int,
              int)>('faliz_render_wav');
  late final int Function(Pointer<Utf8>, int, double, double, int, int, int, int)
      renderStem = _lib.lookupFunction<
          Int32 Function(Pointer<Utf8>, Int32, Double, Double, Int32, Int32,
              Int32, Int32),
          int Function(Pointer<Utf8>, int, double, double, int, int, int,
              int)>('faliz_render_stem');

  // ---- diagnostics ----
  late final int Function(int) stat = _lib.lookupFunction<
      Int32 Function(Int32), int Function(int)>('faliz_stat');
  late final int Function(Pointer<Int32>, Pointer<Float>) midiInNote =
      _lib.lookupFunction<Int32 Function(Pointer<Int32>, Pointer<Float>),
          int Function(Pointer<Int32>, Pointer<Float>)>('faliz_midi_in_note');
}

/// Convenience helper: run [fn] with a temporary native UTF-8 string.
T withNativeString<T>(String value, T Function(Pointer<Utf8>) fn) {
  final ptr = value.toNativeUtf8();
  try {
    return fn(ptr);
  } finally {
    malloc.free(ptr);
  }
}
