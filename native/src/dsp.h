// FALIZ STUDIO — DSP primitives (header-only, real-time safe).
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace faliz {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 6.28318530717958647692;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float dbToGain(float db) { return db <= -95.0f ? 0.0f : std::pow(10.0f, db * 0.05f); }
inline float gainToDb(float g) { return g <= 1e-6f ? -120.0f : 20.0f * std::log10(g); }
inline float midiToHz(float note) { return 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f); }
inline float fastTanh(float x) { return x / (1.0f + std::fabs(x)); } // cheap, stable

// One-pole parameter smoother (no clicks on knob moves).
struct SmoothedValue {
  float current = 0.0f, target = 0.0f, coeff = 0.002f;
  void setTimeMs(float ms, double sr) { coeff = 1.0f - std::exp(-1.0f / (0.001f * ms * (float)sr)); }
  void reset(float v) { current = target = v; }
  inline float next() { current += (target - current) * coeff; return current; }
};

enum class Wave : int { Sine = 0, Saw = 1, Square = 2, Triangle = 3, Noise = 4, Pulse = 5 };

// PolyBLEP band-limited oscillator.
struct Oscillator {
  double phase = 0.0;     // 0..1
  double inc = 0.0;
  float lastOut = 0.0f;
  uint32_t rng = 0x9E3779B9u;

  void setFreq(double hz, double sr) { inc = clampd(hz / sr, 0.0, 0.45); }
  void reset(double p = 0.0) { phase = p; }

  inline float noise() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float)((int32_t)rng) * 4.6566129e-10f;
  }

  static inline double polyBlep(double t, double dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
  }

  inline float tick(Wave w) {
    float out = 0.0f;
    switch (w) {
      case Wave::Sine: out = (float)std::sin(phase * kTwoPi); break;
      case Wave::Saw: {
        double t = phase;
        out = (float)(2.0 * t - 1.0 - polyBlep(t, inc));
        break;
      }
      case Wave::Square: {
        double t = phase;
        out = (t < 0.5) ? 1.0f : -1.0f;
        out += (float)polyBlep(t, inc);
        double t2 = std::fmod(t + 0.5, 1.0);
        out -= (float)polyBlep(t2, inc);
        break;
      }
      case Wave::Pulse: {
        double t = phase;
        out = (t < 0.25) ? 1.0f : -1.0f;
        out += (float)polyBlep(t, inc);
        double t2 = std::fmod(t + 0.75, 1.0);
        out -= (float)polyBlep(t2, inc);
        break;
      }
      case Wave::Triangle: {
        double t = phase;
        out = (float)(4.0 * std::fabs(t - 0.5) - 1.0);
        break;
      }
      case Wave::Noise:
      default:
        out = noise();
        break;
    }
    phase += inc;
    if (phase >= 1.0) phase -= 1.0;
    lastOut = out;
    return out;
  }
};

// Transistor-ladder style 4-pole lowpass (Zavalishin TPT), stable + musical.
struct LadderFilter {
  double g = 0.0, k = 0.0;
  double s1 = 0, s2 = 0, s3 = 0, s4 = 0;
  double sr = 48000.0;
  float drive = 1.0f;

  void setSampleRate(double s) { sr = s; }
  void setCutoff(float hz) {
    double fc = clampd(hz, 20.0, sr * 0.45);
    g = std::tan(kPi * fc / sr);
  }
  void setResonance(float r) {
    // 0..0.97 maps to a musical 0..~3.6 resonance amount.
    k = 3.7 * clampd(r, 0.0, 0.97);
  }
  inline float process(float in) {
    // Zero-delay-feedback style four-pole low-pass. Feedback is taken from a
    // half-sample prediction and saturated, which keeps the loop bounded even
    // when the cutoff is modulated quickly.
    const double G = g / (1.0 + g);
    const double fb = k * (s4 * 0.5 + s3 * 0.5);
    double x = (in * drive - fb);
    x = std::tanh(x);
    double v = (x - s1) * G;
    const double y1 = v + s1;
    s1 = y1 + v;
    v = (y1 - s2) * G;
    const double y2 = v + s2;
    s2 = y2 + v;
    v = (y2 - s3) * G;
    const double y3 = v + s3;
    s3 = y3 + v;
    v = (y3 - s4) * G;
    const double y4 = v + s4;
    s4 = y4 + v;
    if (!std::isfinite(s4)) { s1 = s2 = s3 = s4 = 0.0; return 0.f; }
    // Compensate the passband loss caused by resonance feedback.
    return (float)(y4 * (1.0 + k * 0.08));
  }
  void reset() { s1 = s2 = s3 = s4 = 0.0; }
};

// Direct-form biquad (RBJ cookbook) for EQ / shelves / band filters.
struct Biquad {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  double z1 = 0, z2 = 0;
  inline float process(float x) {
    double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    if (!std::isfinite(y)) { z1 = z2 = 0; return 0.f; }
    return (float)y;
  }
  void reset() { z1 = z2 = 0; }
  void lowpass(double sr, double f, double q) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double alpha = s / (2 * q);
    double a0 = 1 + alpha;
    b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0;
    a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
  }
  void highpass(double sr, double f, double q) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double alpha = s / (2 * q);
    double a0 = 1 + alpha;
    b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0;
    a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
  }
  void peaking(double sr, double f, double q, double gainDb) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double A = std::pow(10.0, gainDb / 40.0);
    double alpha = s / (2 * q);
    double a0 = 1 + alpha / A;
    b0 = (1 + alpha * A) / a0; b1 = -2 * c / a0; b2 = (1 - alpha * A) / a0;
    a1 = -2 * c / a0; a2 = (1 - alpha / A) / a0;
  }
  void lowShelf(double sr, double f, double q, double gainDb) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double A = std::pow(10.0, gainDb / 40.0), alpha = s / (2 * q);
    double sq = 2 * std::sqrt(A) * alpha;
    double a0 = (A + 1) + (A - 1) * c + sq;
    b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
    b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
    b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
    a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
    a2 = ((A + 1) + (A - 1) * c - sq) / a0;
  }
  void highShelf(double sr, double f, double q, double gainDb) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double A = std::pow(10.0, gainDb / 40.0), alpha = s / (2 * q);
    double sq = 2 * std::sqrt(A) * alpha;
    double a0 = (A + 1) - (A - 1) * c + sq;
    b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
    b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
    b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
    a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
    a2 = ((A + 1) - (A - 1) * c - sq) / a0;
  }
  void bandpass(double sr, double f, double q) {
    double w = kTwoPi * clampd(f, 20, sr * 0.45) / sr, c = std::cos(w), s = std::sin(w);
    double alpha = s / (2 * q);
    double a0 = 1 + alpha;
    b0 = alpha / a0; b1 = 0; b2 = -alpha / a0;
    a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
  }
};

// Attack/Decay/Sustain/Release envelope, exponential segments.
struct Adsr {
  enum Stage { Idle, Attack, Decay, Sustain, Release } stage = Idle;
  float level = 0.0f;
  float attack = 0.005f, decay = 0.15f, sustain = 0.8f, release = 0.25f;
  float sr = 48000.0f;
  float attackCoef = 0, decayCoef = 0, releaseCoef = 0;

  void setSampleRate(float s) { sr = s; recalc(); }
  void set(float a, float d, float sul, float r) {
    attack = std::max(0.0005f, a); decay = std::max(0.001f, d);
    sustain = clampf(sul, 0.f, 1.f); release = std::max(0.002f, r);
    recalc();
  }
  void recalc() {
    attackCoef = 1.0f - std::exp(-1.0f / (attack * sr));
    decayCoef = 1.0f - std::exp(-1.0f / (decay * sr));
    releaseCoef = 1.0f - std::exp(-1.0f / (release * sr));
  }
  void noteOn() { stage = Attack; }
  void noteOff() { if (stage != Idle) stage = Release; }
  void reset() { stage = Idle; level = 0.0f; }
  inline bool active() const { return stage != Idle; }
  inline float tick() {
    switch (stage) {
      case Attack:
        level += (1.0f - level) * attackCoef + 1e-7f;
        if (level >= 0.999f) { level = 1.0f; stage = Decay; }
        break;
      case Decay:
        level += (sustain - level) * decayCoef;
        if (std::fabs(level - sustain) < 0.001f) { level = sustain; stage = Sustain; }
        break;
      case Sustain:
        level = sustain;
        break;
      case Release:
        level += (0.0f - level) * releaseCoef;
        if (level < 0.0005f) { level = 0.0f; stage = Idle; }
        break;
      case Idle:
        level = 0.0f;
        break;
    }
    return level;
  }
};

// Simple fractional-delay line used by chorus/flanger/phaser/delay.
struct DelayLine {
  std::vector<float> buf;
  size_t write = 0;
  double sr = 48000.0;

  void init(double sampleRate, double maxSeconds) {
    sr = sampleRate;
    size_t n = (size_t)(maxSeconds * sampleRate) + 4;
    buf.assign(n, 0.0f);
    write = 0;
  }
  void clear() { std::fill(buf.begin(), buf.end(), 0.0f); }
  inline void push(float v) {
    if (buf.empty()) return;
    buf[write] = v;
    write = (write + 1) % buf.size();
  }
  inline float readAt(double delaySamples) const {
    if (buf.empty()) return 0.f;
    double d = clampd(delaySamples, 0.0, (double)buf.size() - 2.0);
    double rp = (double)write - d;
    while (rp < 0) rp += (double)buf.size();
    size_t i0 = (size_t)rp;
    size_t i1 = (i0 + 1) % buf.size();
    double frac = rp - (double)i0;
    return (float)(buf[i0] * (1.0 - frac) + buf[i1] * frac);
  }
};

// Stereo peak meter with decay.
struct PeakMeter {
  float peakL = 0.f, peakR = 0.f;
  float decay = 0.9995f;
  inline void push(float l, float r) {
    peakL = std::max(std::fabs(l), peakL * decay);
    peakR = std::max(std::fabs(r), peakR * decay);
  }
  void reset() { peakL = peakR = 0.f; }
};

} // namespace faliz
