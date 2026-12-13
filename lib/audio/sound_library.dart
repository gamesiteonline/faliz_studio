// FALIZ STUDIO — original sound library generator.
//
// All one-shots are synthesized from scratch at first launch (no third-party
// samples, no network). Files are written as 16-bit mono 44.1 kHz WAV into
// <filesDir>/Samples so the native sampler can load them directly.
import 'dart:io';
import 'dart:math' as math;
import 'dart:typed_data';

class SampleAsset {
  const SampleAsset(this.name, this.path);
  final String name;
  final String path;
}

class SoundLibrary {
  static const int sampleRate = 44100;

  static const List<String> drumOrder = [
    'Kick 808',
    'Kick Punch',
    'Snare',
    'Clap',
    'Hat Closed',
    'Hat Open',
    'Tom Low',
    'Tom Mid',
    'Tom High',
    'Rim',
    'Cowbell',
    'Shaker',
    'Crash',
    'Sub Bass',
    'Pluck',
    'Stab',
  ];

  static const Map<String, String> _files = {
    'Kick 808': 'kick_808.wav',
    'Kick Punch': 'kick_punch.wav',
    'Snare': 'snare.wav',
    'Clap': 'clap.wav',
    'Hat Closed': 'hat_closed.wav',
    'Hat Open': 'hat_open.wav',
    'Tom Low': 'tom_low.wav',
    'Tom Mid': 'tom_mid.wav',
    'Tom High': 'tom_high.wav',
    'Rim': 'rim.wav',
    'Cowbell': 'cowbell.wav',
    'Shaker': 'shaker.wav',
    'Crash': 'crash.wav',
    'Sub Bass': 'sub_bass.wav',
    'Pluck': 'pluck.wav',
    'Stab': 'stab.wav',
  };

  /// Ensures every built-in sample exists on disk. Returns the loaded list in
  /// [drumOrder] order.
  static Future<List<SampleAsset>> ensure(String filesDir) async {
    final dir = Directory('$filesDir/Samples');
    if (!await dir.exists()) await dir.create(recursive: true);
    final out = <SampleAsset>[];
    for (final name in drumOrder) {
      final file = File('${dir.path}/${_files[name]}');
      if (!await file.exists() || (await file.length()) < 1000) {
        final data = _render(name);
        await file.writeAsBytes(_encodeWav(data), flush: true);
      }
      out.add(SampleAsset(name, file.path));
    }
    return out;
  }

  static List<double> _render(String name) {
    const sr = sampleRate;
    switch (name) {
      case 'Kick 808':
        return _kick(sr, 150, 44, 0.55, 42, 0.35);
      case 'Kick Punch':
        return _kick(sr, 220, 52, 0.16, 30, 0.9);
      case 'Snare':
        return _snare(sr, 0.20);
      case 'Clap':
        return _clap(sr);
      case 'Hat Closed':
        return _hat(sr, 0.055, 0.7);
      case 'Hat Open':
        return _hat(sr, 0.28, 0.5);
      case 'Tom Low':
        return _tom(sr, 110, 70, 0.35);
      case 'Tom Mid':
        return _tom(sr, 170, 110, 0.28);
      case 'Tom High':
        return _tom(sr, 260, 170, 0.22);
      case 'Rim':
        return _rim(sr);
      case 'Cowbell':
        return _cowbell(sr);
      case 'Shaker':
        return _shaker(sr);
      case 'Crash':
        return _crash(sr);
      case 'Sub Bass':
        return _sub(sr);
      case 'Pluck':
        return _pluck(sr);
      case 'Stab':
        return _stab(sr);
    }
    return List<double>.filled(sr ~/ 10, 0);
  }

  static List<double> _kick(
      int sr, double from, double to, double dur, double click, double drive) {
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    var phase = 0.0;
    final rnd = math.Random(7);
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final f = to + (from - to) * math.exp(-t * 28);
      phase += 2 * math.pi * f / sr;
      final env = math.exp(-t / (dur * 0.34));
      var v = math.sin(phase) * env;
      v = (v * (1 + drive)).clamp(-1.2, 1.2);
      v = v / (1 + v.abs() * drive * 0.6);
      if (i < click * sr) {
        v += (rnd.nextDouble() * 2 - 1) * (1 - i / (click * sr)) * 0.5;
      }
      out[i] = v;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _snare(int sr, double dur) {
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final rnd = math.Random(23);
    var hp = 0.0;
    var prev = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t * 26);
      final noise = rnd.nextDouble() * 2 - 1;
      hp = noise - prev + 0.86 * hp;
      prev = noise;
      final tone = math.sin(2 * math.pi * 185 * t) * math.exp(-t * 38);
      out[i] = (hp * 0.62 + tone * 0.5) * env;
    }
    return _fadeTail(out, sr, 0.008);
  }

  static List<double> _clap(int sr) {
    const dur = 0.22;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final rnd = math.Random(31);
    var hp = 0.0;
    var prev = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      var env = 0.0;
      for (final c in const [0.0, 0.012, 0.025]) {
        if (t >= c) env = math.max(env, math.exp(-(t - c) * 34));
      }
      final noise = rnd.nextDouble() * 2 - 1;
      hp = noise - prev + 0.8 * hp;
      prev = noise;
      out[i] = hp * env * 0.7;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _hat(int sr, double dur, double toneMix) {
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final rnd = math.Random(41);
    var hp = 0.0;
    var prev = 0.0;
    var phase = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t / (dur * 0.22));
      final noise = rnd.nextDouble() * 2 - 1;
      hp = noise - prev + 0.55 * hp;
      prev = noise;
      phase += 2 * math.pi * 7800 / sr;
      out[i] = (hp * 0.75 + math.sin(phase) * 0.25) * env * toneMix;
    }
    return _fadeTail(out, sr, 0.004);
  }

  static List<double> _tom(int sr, double from, double to, double dur) {
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    var phase = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final f = to + (from - to) * math.exp(-t * 18);
      phase += 2 * math.pi * f / sr;
      final env = math.exp(-t / (dur * 0.3));
      out[i] = math.sin(phase) * env * 0.85;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _rim(int sr) {
    const dur = 0.07;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t * 90);
      out[i] = (math.sin(2 * math.pi * 1720 * t) * 0.5 +
              math.sin(2 * math.pi * 830 * t) * 0.5) *
          env;
    }
    return _fadeTail(out, sr, 0.003);
  }

  static List<double> _cowbell(int sr) {
    const dur = 0.32;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t * 14);
      final a = math.sin(2 * math.pi * 540 * t);
      final b = math.sin(2 * math.pi * 800 * t);
      out[i] = (a.sign * 0.35 + b.sign * 0.35) * env;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _shaker(int sr) {
    const dur = 0.11;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final rnd = math.Random(53);
    var hp = 0.0;
    var prev = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.sin(math.pi * t / dur) * 0.6;
      final noise = rnd.nextDouble() * 2 - 1;
      hp = noise - prev + 0.5 * hp;
      prev = noise;
      out[i] = hp * env;
    }
    return _fadeTail(out, sr, 0.005);
  }

  static List<double> _crash(int sr) {
    const dur = 1.4;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final rnd = math.Random(67);
    var hp = 0.0;
    var prev = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t * 2.1);
      final noise = rnd.nextDouble() * 2 - 1;
      hp = noise - prev + 0.7 * hp;
      prev = noise;
      out[i] = hp * env * 0.8;
    }
    return _fadeTail(out, sr, 0.05);
  }

  static List<double> _sub(int sr) {
    const dur = 0.6;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    var phase = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      phase += 2 * math.pi * 49 / sr;
      final env = math.exp(-t * 2.6) * (1 - math.exp(-t * 260));
      out[i] = math.sin(phase) * env;
    }
    return _fadeTail(out, sr, 0.02);
  }

  static List<double> _pluck(int sr) {
    const dur = 0.5;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    var phase = 0.0;
    var lp = 0.0;
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      phase += 2 * math.pi * 220 / sr;
      final saw = 2 * ((phase / (2 * math.pi)) % 1) - 1;
      lp += (saw - lp) * 0.12;
      final env = math.exp(-t * 7) * (1 - math.exp(-t * 500));
      out[i] = lp * env * 0.8;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _stab(int sr) {
    const dur = 0.42;
    final n = (dur * sr).round();
    final out = List<double>.filled(n, 0);
    final freqs = [261.63, 329.63, 392.0, 523.25];
    for (var i = 0; i < n; i++) {
      final t = i / sr;
      final env = math.exp(-t * 9) * (1 - math.exp(-t * 400));
      var v = 0.0;
      for (var k = 0; k < freqs.length; k++) {
        v += math.sin(2 * math.pi * freqs[k] * t + k) * 0.25;
      }
      out[i] = v * env * 0.8;
    }
    return _fadeTail(out, sr, 0.01);
  }

  static List<double> _fadeTail(List<double> data, int sr, double seconds) {
    final n = (seconds * sr).round();
    if (n <= 0 || n > data.length) return data;
    for (var i = 0; i < n; i++) {
      data[data.length - 1 - i] *= i / n;
    }
    return data;
  }

  /// Minimal 16-bit PCM WAV encoder (RIFF).
  static Uint8List _encodeWav(List<double> samples) {
    final data = ByteData(44 + samples.length * 2);
    void ascii(int offset, String s) {
      for (var i = 0; i < s.length; i++) {
        data.setUint8(offset + i, s.codeUnitAt(i));
      }
    }

    final dataSize = samples.length * 2;
    ascii(0, 'RIFF');
    data.setUint32(4, 36 + dataSize, Endian.little);
    ascii(8, 'WAVE');
    ascii(12, 'fmt ');
    data.setUint32(16, 16, Endian.little);
    data.setUint16(20, 1, Endian.little);
    data.setUint16(22, 1, Endian.little);
    data.setUint32(24, sampleRate, Endian.little);
    data.setUint32(28, sampleRate * 2, Endian.little);
    data.setUint16(32, 2, Endian.little);
    data.setUint16(34, 16, Endian.little);
    ascii(36, 'data');
    data.setUint32(40, dataSize, Endian.little);
    var peak = 0.0;
    for (final s in samples) {
      peak = math.max(peak, s.abs());
    }
    final norm = peak > 0.98 ? 0.98 / peak : 1.0;
    for (var i = 0; i < samples.length; i++) {
      final v = (samples[i] * norm * 32767).round().clamp(-32768, 32767);
      data.setInt16(44 + i * 2, v, Endian.little);
    }
    return data.buffer.asUint8List();
  }
}
