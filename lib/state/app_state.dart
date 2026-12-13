// FALIZ STUDIO — application state. Owns the native engine, the demo project
// and all UI-facing telemetry. Plain ChangeNotifier: no third-party packages.
import 'dart:async';
import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';

import '../audio/sound_library.dart';
import '../ffi/faliz_engine.dart';
import '../theme/faliz_theme.dart';

class TrackInfo {
  TrackInfo({
    required this.id,
    required this.type,
    required this.name,
    required this.colorIndex,
  });

  final int id;
  final int type; // 0 audio, 1 midi, 2 drum
  String name;
  final int colorIndex;
  bool mute = false;
  bool solo = false;
  bool armed = false;
  double volume = 0.8;
  double pan = 0.5;
  int instrument = 0;
  double peakL = 0;
  double peakR = 0;

  Color get color =>
      FalizColors.trackPalette[colorIndex % FalizColors.trackPalette.length];

  String get typeLabel => switch (type) {
        0 => 'AUDIO',
        1 => 'MIDI',
        _ => 'DRUM',
      };
}

class MasterFx {
  MasterFx(this.id, this.type, this.enabled);
  final int id;
  final FalizFx type;
  bool enabled;
}

class AppState extends ChangeNotifier {
  static final AppState instance = AppState._();
  AppState._();

  static const _channel = MethodChannel('faliz/paths');

  FalizEngine? engine;
  String status = 'BOOTING';
  String lastError = '';
  String filesDir = '';
  String exportsDir = '';
  bool audioRunning = false;
  bool ready = false;

  double bpm = 120;
  double positionBeats = 0;
  bool playing = false;
  double masterVolume = 0.8;
  double peakL = 0;
  double peakR = 0;
  double lufs = -70;
  int voices = 0;
  int xruns = 0;
  int cpuPermille = 0;

  final List<TrackInfo> tracks = [];
  final List<MasterFx> masterFx = [];
  final List<SampleAsset> sampleAssets = [];
  final Map<String, int> sampleIds = {};
  int selectedTrackId = -1;

  Timer? _poll;
  bool _builtDemo = false;

  String get samplesPath => '$filesDir/Samples';

  TrackInfo? get selectedTrack {
    for (final t in tracks) {
      if (t.id == selectedTrackId) return t;
    }
    return tracks.isEmpty ? null : tracks.first;
  }

  TrackInfo? trackById(int id) {
    for (final t in tracks) {
      if (t.id == id) return t;
    }
    return null;
  }

  Future<void> init() async {
    try {
      filesDir = await _channel.invokeMethod<String>('filesDir') ?? '';
      exportsDir = '$filesDir/Exports';
      await Directory(exportsDir).create(recursive: true);
    } catch (e) {
      lastError = 'paths: $e';
    }

    try {
      sampleAssets
        ..clear()
        ..addAll(await SoundLibrary.ensure(filesDir));
    } catch (e) {
      lastError = 'sound library: $e';
    }

    try {
      final e = FalizEngine.open();
      engine = e;
      if (filesDir.isNotEmpty) withNativeString(filesDir, e.setFilesDir);
      final r = e.create(48000, 256);
      if (r != 0) {
        lastError = 'engine_create failed: ${e.lastError}';
        status = 'ERROR';
        notifyListeners();
        return;
      }
      e.setTempo(bpm);
      e.setMetronome(0, 0);
      final started = e.start();
      audioRunning = started == 0;
      if (!audioRunning) lastError = e.lastError;
      for (final a in sampleAssets) {
        final id = withNativeString(a.path, e.sampleLoad);
        if (id >= 0) sampleIds[a.name] = id;
      }
      status = audioRunning ? 'ONLINE' : 'AUDIO OFFLINE';
      ready = true;
      if (!_builtDemo && e.trackCount() == 0) {
        buildDemoProject();
        _builtDemo = true;
      }
    } catch (e) {
      lastError = 'native: $e';
      status = 'NO ENGINE';
    }
    _poll?.cancel();
    _poll = Timer.periodic(const Duration(milliseconds: 60), (_) => _tick());
    notifyListeners();
  }

  void _tick() {
    final e = engine;
    if (e == null) return;
    try {
      audioRunning = e.isRunning() == 1;
      positionBeats = e.positionBeats();
      playing = e.isPlaying() == 1;
      peakL = e.masterPeak(0);
      peakR = e.masterPeak(1);
      lufs = e.masterLufs();
      voices = e.stat(1);
      xruns = e.stat(0);
      cpuPermille = e.stat(2);
      for (final t in tracks) {
        t.peakL = e.trackPeak(t.id, 0);
        t.peakR = e.trackPeak(t.id, 1);
      }
      notifyListeners();
    } catch (_) {
      // Engine was destroyed or the device rotated audio; keep the UI alive.
    }
  }

  // -------------------------------------------------------------------------
  // Project
  // -------------------------------------------------------------------------

  void buildDemoProject() {
    final e = engine;
    if (e == null) return;
    e.panic();
    while (e.trackCount() > 0) {
      e.trackRemove(e.trackIdAt(0));
    }
    tracks.clear();
    masterFx.clear();

    final lead = e.trackAdd(1);
    tracks.add(TrackInfo(
        id: lead, type: 1, name: 'Neon Lead', colorIndex: 0));
    withNativeString('Analog Lead', (p) => e.presetApply(lead, p));
    e.trackSet(lead, TrackParam.volume, 0.72);

    final bass = e.trackAdd(1);
    tracks.add(TrackInfo(id: bass, type: 1, name: 'Sub Bass', colorIndex: 1));
    withNativeString('808 Bass', (p) => e.presetApply(bass, p));
    e.trackSet(bass, TrackParam.volume, 0.8);

    final drums = e.trackAdd(2);
    tracks.add(TrackInfo(id: drums, type: 2, name: 'Drum Machine', colorIndex: 2));
    e.trackSet(drums, TrackParam.volume, 0.85);
    _mapDrums(drums);
    e.patternSetSteps(drums, 16);

    // Lead melody: A minor, 8 bars.
    const melody = <List<num>>[
      [69, 0, 1.5],
      [72, 1.5, 0.5],
      [76, 2, 1],
      [72, 3, 1],
      [69, 4, 1.5],
      [67, 5.5, 0.5],
      [64, 6, 2],
      [67, 8, 1.5],
      [69, 9.5, 0.5],
      [72, 10, 1],
      [76, 11, 1],
      [74, 12, 1.5],
      [72, 13.5, 0.5],
      [69, 14, 2],
      [64, 16, 1.5],
      [67, 17.5, 0.5],
      [69, 18, 1],
      [72, 19, 1],
      [76, 20, 1.5],
      [77, 21.5, 0.5],
      [76, 22, 2],
      [74, 24, 1.5],
      [72, 25.5, 0.5],
      [69, 26, 1],
      [67, 27, 1],
      [64, 28, 2],
      [57, 30, 2],
    ];
    for (final n in melody) {
      e.noteAdd(lead, 0, n[0].toInt(), n[1].toDouble(), n[2].toDouble(), 0.85);
    }
    // Bass root movement: A - F - C - G.
    const roots = [45, 41, 48, 43];
    for (var bar = 0; bar < 8; bar++) {
      final root = roots[bar % 4];
      e.noteAdd(bass, 0, root, bar * 4.0, 1.6, 0.95);
      e.noteAdd(bass, 0, root, bar * 4.0 + 2.0, 1.2, 0.8);
    }

    // Drum pattern: kick / snare / hats.
    const kick = 0;
    const snare = 1;
    const hat = 2;
    for (final s in const [0, 4, 8, 12]) {
      e.patternSetStep(drums, s, kick, 1.0, 1);
    }
    for (final s in const [4, 12]) {
      e.patternSetStep(drums, s, snare, 0.9, 1);
    }
    for (var s = 0; s < 16; s += 2) {
      e.patternSetStep(drums, s, hat, 0.55, 1);
    }
    e.patternSetStep(drums, 14, 4, 0.7, 1); // open hat

    // Master chain: gentle glue + space.
    _addFx(FalizFx.limiter);
    _addFx(FalizFx.reverb);
    selectedTrackId = lead;
    notifyListeners();
  }

  void _mapDrums(int trackId) {
    final e = engine;
    if (e == null) return;
    final order = SoundLibrary.drumOrder;
    for (var i = 0; i < order.length; i++) {
      final id = sampleIds[order[i]];
      if (id != null && id >= 0) {
        e.drumMap(trackId, i, id, 1.0);
      }
    }
  }

  // -------------------------------------------------------------------------
  // Transport
  // -------------------------------------------------------------------------

  void toggleTransport() {
    final e = engine;
    if (e == null) return;
    if (e.isPlaying() == 1) {
      e.pause();
    } else {
      e.play();
    }
    playing = e.isPlaying() == 1;
    notifyListeners();
  }

  void stop() {
    final e = engine;
    if (e == null) return;
    e.stopTransport();
    e.allNotesOff();
    positionBeats = 0;
    playing = false;
    notifyListeners();
  }

  void setTempo(double value) {
    bpm = value.clamp(40, 240);
    engine?.setTempo(bpm);
    notifyListeners();
  }

  void toggleEngine() {
    final e = engine;
    if (e == null) return;
    if (e.isRunning() == 1) {
      e.stop();
    } else {
      e.start();
    }
    audioRunning = e.isRunning() == 1;
    notifyListeners();
  }

  // -------------------------------------------------------------------------
  // Tracks
  // -------------------------------------------------------------------------

  void addTrack(int type) {
    final e = engine;
    if (e == null) return;
    final id = e.trackAdd(type);
    if (id < 0) {
      lastError = e.lastError;
      notifyListeners();
      return;
    }
    final index = tracks.length;
    final name = switch (type) {
      0 => 'Audio ${index + 1}',
      1 => 'Synth ${index + 1}',
      _ => 'Drums ${index + 1}',
    };
    final t = TrackInfo(id: id, type: type, name: name, colorIndex: index);
    tracks.add(t);
    if (type == 2) {
      _mapDrums(id);
      e.patternSetSteps(id, 16);
    }
    selectedTrackId = id;
    notifyListeners();
  }

  void removeTrack(int id) {
    engine?.trackRemove(id);
    tracks.removeWhere((t) => t.id == id);
    if (selectedTrackId == id) {
      selectedTrackId = tracks.isEmpty ? -1 : tracks.first.id;
    }
    notifyListeners();
  }

  void setTrackVolume(int id, double v) {
    engine?.trackSet(id, TrackParam.volume, v);
    trackById(id)?.volume = v;
    notifyListeners();
  }

  void setTrackPan(int id, double v) {
    engine?.trackSet(id, TrackParam.pan, v);
    trackById(id)?.pan = v;
    notifyListeners();
  }

  void toggleMute(int id) {
    final t = trackById(id);
    if (t == null) return;
    t.mute = !t.mute;
    engine?.trackSet(id, TrackParam.mute, t.mute ? 1 : 0);
    notifyListeners();
  }

  void toggleSolo(int id) {
    final t = trackById(id);
    if (t == null) return;
    t.solo = !t.solo;
    engine?.trackSet(id, TrackParam.solo, t.solo ? 1 : 0);
    notifyListeners();
  }

  void selectTrack(int id) {
    selectedTrackId = id;
    notifyListeners();
  }

  void setInstrumentParam(int id, int param, double value) {
    engine?.instrumentSet(id, param, value);
    notifyListeners();
  }

  double instrumentParam(int id, int param, double fallback) {
    final e = engine;
    if (e == null) return fallback;
    return e.instrumentGet(id, param);
  }

  void applyPreset(String name) {
    final t = selectedTrack;
    final e = engine;
    if (t == null || e == null || t.type != 1) return;
    withNativeString(name, (p) => e.presetApply(t.id, p));
    notifyListeners();
  }

  // -------------------------------------------------------------------------
  // Step sequencer + notes
  // -------------------------------------------------------------------------

  void setStep(int trackId, int step, int pad, bool on) {
    engine?.patternSetStep(trackId, step, pad, on ? 0.85 : 0.0, on ? 1 : 0);
    notifyListeners();
  }

  void noteOn(int trackId, int pitch, double velocity) {
    engine?.noteOn(trackId, pitch, velocity);
  }

  void noteOff(int trackId, int pitch) {
    engine?.noteOff(trackId, pitch);
  }

  void previewSample(int pad) {
    final t = selectedTrack;
    if (t == null) return;
    final target = t.type == 2 ? t.id : tracks.firstWhere(
          (x) => x.type == 2,
          orElse: () => t,
        ).id;
    if (trackById(target)!.type != 2) return;
    engine?.noteOn(target, pad, 0.9);
    Timer(const Duration(milliseconds: 420), () {
      engine?.noteOff(target, pad);
    });
  }

  // -------------------------------------------------------------------------
  // Effects
  // -------------------------------------------------------------------------

  void _addFx(FalizFx type) {
    final e = engine;
    if (e == null || type == FalizFx.none) return;
    final id = e.fxAdd(-1, type.index);
    if (id < 0) return;
    if (type == FalizFx.reverb) {
      e.fxSet(id, FxParam.mix, 0.22);
      e.fxSet(id, FxParam.p0, 0.55); // room size
    } else if (type == FalizFx.limiter) {
      e.fxSet(id, FxParam.mix, 1.0);
      e.fxSet(id, FxParam.p0, 0.95); // ceiling
    } else if (type == FalizFx.compressor) {
      e.fxSet(id, FxParam.mix, 0.6);
    } else if (type == FalizFx.delay) {
      e.fxSet(id, FxParam.mix, 0.2);
      e.fxSet(id, FxParam.p0, 0.28);
    }
    masterFx.add(MasterFx(id, type, true));
    notifyListeners();
  }

  void addMasterFx(FalizFx type) => _addFx(type);

  void removeFx(int id) {
    engine?.fxRemove(id);
    masterFx.removeWhere((f) => f.id == id);
    notifyListeners();
  }

  void toggleFx(FalizFx fx) {
    final item = masterFx.firstWhere((f) => f.type == fx);
    item.enabled = !item.enabled;
    engine?.fxEnable(item.id, item.enabled ? 1 : 0);
    notifyListeners();
  }

  void setFxParam(int fxId, int param, double value) {
    engine?.fxSet(fxId, param, value);
    notifyListeners();
  }

  // -------------------------------------------------------------------------
  // Master / export
  // -------------------------------------------------------------------------

  void setMasterVolume(double v) {
    masterVolume = v.clamp(0.0, 1.5);
    engine?.masterSet(0, masterVolume);
    notifyListeners();
  }

  Future<String?> renderMix({double endBeat = 32}) async {
    final e = engine;
    if (e == null) return null;
    await Directory(exportsDir).create(recursive: true);
    final stamp = DateTime.now()
        .toIso8601String()
        .replaceAll(':', '')
        .replaceAll('-', '')
        .split('.')
        .first;
    final path = '$exportsDir/FALIZ_Mix_$stamp.wav';
    final rc = withNativeString(
      path,
      (p) => e.renderWav(p, 0, endBeat, 44100, 2, 24, 1, 1),
    );
    if (rc != 0) {
      lastError = e.lastError;
      notifyListeners();
      return null;
    }
    return path;
  }

  void testTone() {
    final e = engine;
    if (e == null) return;
    final t = selectedTrack ?? (tracks.isEmpty ? null : tracks.first);
    final id = t?.id;
    if (id == null) return;
    e.noteOn(id, 69, 0.9);
    Timer(const Duration(milliseconds: 500), () {
      e.noteOff(id, 69);
    });
  }

  void panic() {
    engine?.panic();
    notifyListeners();
  }

  @override
  void dispose() {
    _poll?.cancel();
    super.dispose();
  }
}
