// FALIZ STUDIO — effects implementation.
#include "effects.h"
#include <cmath>

namespace faliz {

static const int kCombTuning[8] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
static const int kAllpassTuning[4] = {556, 441, 341, 225};
static const int kStereoSpread = 23;

void FxUnit::init(double sampleRate) {
  sr = sampleRate;
  sr_ = sampleRate;
  reset();
  distL.setSampleRate(sampleRate);
  distR.setSampleRate(sampleRate);
}

void FxUnit::prepare(double sampleRate, int fxType) {
  init(sampleRate);
  const double scale = sampleRate / 44100.0;
  type = fxType;
  auto ensure = [&](std::vector<float>& b, size_t n) {
    if (b.size() < n) b.assign(n, 0.0f);
  };
  if (fxType == 5) {
    for (int i = 0; i < 8; ++i) {
      ensure(combBufL[i], (size_t)((kCombTuning[i] + 4) * scale) + 8);
      ensure(combBufR[i], (size_t)((kCombTuning[i] + kStereoSpread + 4) * scale) + 8);
      combIdxL[i] = combIdxR[i] = 0;
    }
    for (int i = 0; i < 4; ++i) {
      ensure(apBufL[i], (size_t)((kAllpassTuning[i] + 4) * scale) + 8);
      ensure(apBufR[i], (size_t)((kAllpassTuning[i] + kStereoSpread + 4) * scale) + 8);
      apIdxL[i] = apIdxR[i] = 0;
    }
    if (preL.buf.empty()) { preL.init(sampleRate, 0.3); preR.init(sampleRate, 0.3); }
  } else if (fxType == 6) {
    if (delayL.buf.empty()) {
      delayL.init(sampleRate, 2.2); delayR.init(sampleRate, 2.2);
      preL.init(sampleRate, 0.05); preR.init(sampleRate, 0.05);
    }
  } else if (fxType == 7 || fxType == 8) {
    if (chorusL.buf.empty()) { chorusL.init(sampleRate, 0.12); chorusR.init(sampleRate, 0.12); }
    if (fxType == 8 && flangerL.buf.empty()) { flangerL.init(sampleRate, 0.04); flangerR.init(sampleRate, 0.04); }
  } else if (fxType == 9) {
    for (int i = 0; i < 8; ++i) if (apL[i].buf.empty()) { apL[i].init(sampleRate, 0.02); apR[i].init(sampleRate, 0.02); }
  }
  reset();
}

void FxUnit::reset() {
  eqLowL.reset(); eqLowR.reset(); eqMidL.reset(); eqMidR.reset();
  eqHighL.reset(); eqHighR.reset(); toneL.reset(); toneR.reset();
  deessL.reset(); deessR.reset(); hpL.reset(); hpR.reset();
  distL.reset(); distR.reset();
  envL = envR = 0; gainL = gainR = 1;
  gateEnvL = gateEnvR = 0; gateHoldL = gateHoldR = 0;
  peakEnv = 0; limGain = limTarget = 1;
  for (int i = 0; i < 8; ++i) { combLP_L[i] = combLP_R[i] = 0; }
  for (int i = 0; i < 8; ++i) {
    std::fill(combBufL[i].begin(), combBufL[i].end(), 0.0f);
    std::fill(combBufR[i].begin(), combBufR[i].end(), 0.0f);
  }
  for (int i = 0; i < 4; ++i) {
    std::fill(apBufL[i].begin(), apBufL[i].end(), 0.0f);
    std::fill(apBufR[i].begin(), apBufR[i].end(), 0.0f);
  }
  delayL.clear(); delayR.clear(); chorusL.clear(); chorusR.clear();
  flangerL.clear(); flangerR.clear();
  phaserPhase = 0; lfoPhase = 0; lastEq0 = lastEq2 = lastEq5 = -999;
}

void FxUnit::updateFilters() {
  const float g0 = param(0), g2 = param(2), g5 = param(5);
  if (g0 != lastEq0) {
    eqLowL.lowShelf(sr, param(1) > 0 ? param(1) : 120.0, 0.7, g0);
    eqLowR = eqLowL; lastEq0 = g0;
  }
  if (g2 != lastEq2) {
    eqMidL.peaking(sr, param(3) > 0 ? param(3) : 1000.0, param(4) > 0 ? param(4) : 1.0, g2);
    eqMidR = eqMidL; lastEq2 = g2;
  }
  if (g5 != lastEq5) {
    eqHighL.highShelf(sr, param(6) > 0 ? param(6) : 8000.0, 0.7, g5);
    eqHighR = eqHighL; lastEq5 = g5;
  }
}

void FxUnit::processBuffer(float* l, float* r, int frames) {
  if (!enabled || type == 0) return;
  for (int i = 0; i < frames; ++i) {
    float a = l[i], b = r[i];
    process(a, b);
    l[i] = a; r[i] = b;
  }
}

void FxUnit::process(float& l, float& r) {
  if (!enabled || type == 0) return;
  float inL = l, inR = r;
  switch (type) {
    case 1: doEq(l, r); break;
    case 2: doCompressor(l, r); break;
    case 3: doLimiter(l, r); break;
    case 4: doGate(l, r); break;
    case 5: doReverb(l, r); break;
    case 6: doDelay(l, r); break;
    case 7: doChorus(l, r); break;
    case 8: doFlanger(l, r); break;
    case 9: doPhaser(l, r); break;
    case 10: doDistortion(l, r); break;
    case 11: doSaturation(l, r); break;
    case 12: doStereoWidth(l, r); break;
    case 13: doTransient(l, r); break;
    case 14: doDeEsser(l, r); break;
    case 15: doTremolo(l, r); break;
    case 16: doAutoPan(l, r); break;
    default: break;
  }
  const float mix = clampf(param(8), 0.f, 1.f);
  if (type >= 5 && type != 12 && type != 13 && type != 14 && mix < 0.999f) {
    l = inL * (1.0f - mix) + l * mix;
    r = inR * (1.0f - mix) + r * mix;
  }
}

void FxUnit::doEq(float& l, float& r) {
  updateFilters();
  l = eqLowL.process(l); l = eqMidL.process(l); l = eqHighL.process(l);
  r = eqLowR.process(r); r = eqMidR.process(r); r = eqHighR.process(r);
}

void FxUnit::doCompressor(float& l, float& r) {
  const float thresh = param(0) < 0 ? param(0) : -18.0f;
  const float ratio = param(1) > 1 ? param(1) : 3.0f;
  const float atk = (param(2) > 0 ? param(2) : 10.0f) * 0.001f * (float)sr;
  const float rel = (param(3) > 0 ? param(3) : 120.0f) * 0.001f * (float)sr;
  const float makeup = dbToGain(param(4));
  const float knee = param(5) > 0 ? param(5) : 6.0f;
  const float aCoef = 1.0f - std::exp(-1.0f / std::max(1.0f, atk));
  const float rCoef = 1.0f - std::exp(-1.0f / std::max(1.0f, rel));

  const float detL = std::fabs(l), detR = std::fabs(r);
  const float det = std::max(detL, detR);
  envL += (det - envL) * (det > envL ? aCoef : rCoef);
  float db = gainToDb(envL + 1e-9f);
  float over = db - thresh;
  float reduceDb = 0.0f;
  if (over > knee * 0.5f) {
    reduceDb = over - over / ratio;
  } else if (over > -knee * 0.5f) {
    float x = over + knee * 0.5f;
    reduceDb = (x * x) / (2.0f * knee) * (1.0f - 1.0f / ratio);
  }
  const float target = dbToGain(-reduceDb) * makeup;
  gainL += (target - gainL) * (target < gainL ? aCoef : rCoef);
  l *= gainL; r *= gainL;
}

void FxUnit::doLimiter(float& l, float& r) {
  const float ceil = dbToGain(param(0) < 0 ? param(0) : -0.3f);
  const float relMs = param(1) > 0 ? param(1) : 80.0f;
  const float relCoef = 1.0f - std::exp(-1.0f / (relMs * 0.001f * (float)sr));
  const float peak = std::max(std::fabs(l), std::fabs(r));
  peakEnv = std::max(peak, peakEnv * (1.0f - relCoef));
  float target = 1.0f;
  if (peakEnv > ceil) target = ceil / peakEnv;
  if (target < limGain) limGain = target;
  else limGain += (1.0f - limGain) * relCoef;
  l = std::tanh(l * limGain);
  r = std::tanh(r * limGain);
}

void FxUnit::doGate(float& l, float& r) {
  const float thresh = dbToGain(param(0) < 0 ? param(0) : -45.0f);
  const float atk = 1.0f - std::exp(-1.0f / std::max(1.0f, param(1) * 0.001f * (float)sr));
  const float holdN = std::max(1.0f, (param(2) > 0 ? param(2) : 30.0f) * 0.001f * (float)sr);
  const float rel = 1.0f - std::exp(-1.0f / std::max(1.0f, param(3) * 0.001f * (float)sr));
  const float det = std::max(std::fabs(l), std::fabs(r));
  if (det > thresh) { gateHoldL = holdN; gateEnvL += (1.0f - gateEnvL) * atk; }
  else if (gateHoldL > 0) gateHoldL -= 1.0f;
  else gateEnvL += (0.0f - gateEnvL) * rel;
  l *= gateEnvL; r *= gateEnvL;
}

void FxUnit::doReverb(float& l, float& r) {
  const float size = clampf(param(0) > 0 ? param(0) : 0.65f, 0.05f, 0.98f);
  const float decay = clampf(param(1) > 0 ? param(1) : 0.5f, 0.0f, 0.98f);
  const float damp = clampf(param(2) >= 0 ? param(2) : 0.45f, 0.0f, 0.99f);
  const float preMs = clampf(param(3), 0.f, 150.f);
  const float width = clampf(param(4) > 0 ? param(4) : 1.0f, 0.f, 1.5f);
  const float toneHz = param(5) > 0 ? param(5) : 6000.f;

  preL.push(l); preR.push(r);
  float inL = preL.readAt(preMs * 0.001 * sr);
  float inR = preR.readAt(preMs * 0.001 * sr);
  const float feedback = 0.7f + 0.28f * decay;

  float outL = 0, outR = 0;
  for (int i = 0; i < 8; ++i) {
    auto& bl = combBufL[i]; auto& br = combBufR[i];
    float yl = bl[combIdxL[i]];
    float yr = br[combIdxR[i]];
    combLP_L[i] = yl * (1.0f - damp) + combLP_L[i] * damp;
    combLP_R[i] = yr * (1.0f - damp) + combLP_R[i] * damp;
    bl[combIdxL[i]] = inL * 0.035f + combLP_L[i] * feedback * (1.0f - 0.08f * i / 8.0f);
    br[combIdxR[i]] = inR * 0.035f + combLP_R[i] * feedback * (1.0f - 0.08f * i / 8.0f);
    combIdxL[i] = (combIdxL[i] + 1) % (int)bl.size();
    combIdxR[i] = (combIdxR[i] + 1) % (int)br.size();
    outL += yl; outR += yr;
  }
  for (int i = 0; i < 4; ++i) {
    auto& al = apBufL[i]; auto& ar = apBufR[i];
    float bufL = al[apIdxL[i]];
    float yl = -outL + bufL;
    al[apIdxL[i]] = outL + bufL * 0.5f;
    apIdxL[i] = (apIdxL[i] + 1) % (int)al.size();
    outL = yl * 0.6f + outL * 0.2f;

    float bufR = ar[apIdxR[i]];
    float yr = -outR + bufR;
    ar[apIdxR[i]] = outR + bufR * 0.5f;
    apIdxR[i] = (apIdxR[i] + 1) % (int)ar.size();
    outR = yr * 0.6f + outR * 0.2f;
  }
  // simple tone control on wet signal
  if (toneHz > 1000.0f && (int)toneHz != (int)lastInL) {
    toneL.lowpass(sr, toneHz, 0.707);
    toneR = toneL;
    lastInL = toneHz;
  }
  outL = toneL.process(outL);
  outR = toneR.process(outR);
  float mid = (outL + outR) * 0.5f;
  l = mid + (outL - mid) * width;
  r = mid + (outR - mid) * width;
}

void FxUnit::doDelay(float& l, float& r) {
  const float timeMs = clampf(param(0) > 0 ? param(0) : 375.f, 5.f, 2000.f);
  const float fb = clampf(param(1), 0.f, 0.95f);
  const float pingpong = clampf(param(2), 0.f, 1.f);
  const float toneHz = param(3) > 0 ? param(3) : 5000.f;
  const float d = timeMs * 0.001 * sr;

  delayL.push(l + delayR.readAt(d) * fb * 0.5f);
  delayR.push(r + delayL.readAt(d) * fb * 0.5f);
  float dl = delayL.readAt(d);
  float dr = delayR.readAt(d);
  if (pingpong > 0.01f) {
    float t = dl; dl = dl * (1 - pingpong) + dr * pingpong; dr = dr * (1 - pingpong) + t * pingpong;
  }
  if ((int)toneHz != (int)lastInL) { toneL.lowpass(sr, toneHz, 0.6); toneR = toneL; lastInL = toneHz; }
  dl = toneL.process(dl);
  dr = toneR.process(dr);
  l += dl; r += dr;
}

void FxUnit::doChorus(float& l, float& r) {
  const float rate = clampf(param(0) > 0 ? param(0) : 0.6f, 0.05f, 8.f);
  const float depth = clampf(param(1) >= 0 ? param(1) : 0.4f, 0.f, 1.f);
  const float base = clampf(param(3) > 0 ? param(3) : 18.f, 2.f, 40.f);
  lfoPhase += rate / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  const float sL = std::sin(lfoPhase * (float)kTwoPi);
  const float sR = std::sin((lfoPhase + 0.25f) * (float)kTwoPi);
  chorusL.push(l); chorusR.push(r);
  float dl = chorusL.readAt((base + sL * depth * 8.0f) * 0.001 * sr);
  float dr = chorusR.readAt((base + sR * depth * 8.0f) * 0.001 * sr);
  l = l * 0.7f + dl * 0.7f;
  r = r * 0.7f + dr * 0.7f;
}

void FxUnit::doFlanger(float& l, float& r) {
  const float rate = clampf(param(0) > 0 ? param(0) : 0.25f, 0.02f, 5.f);
  const float depth = clampf(param(1) >= 0 ? param(1) : 0.7f, 0.f, 1.f);
  const float fb = clampf(param(2), -0.9f, 0.9f);
  lfoPhase += rate / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  const float s = 0.5f + 0.5f * std::sin(lfoPhase * (float)kTwoPi);
  const double d = (0.5 + s * depth * 6.0) * 0.001 * sr;
  chorusL.push(l + flangerL.readAt(d) * fb);
  chorusR.push(r + flangerR.readAt(d) * fb);
  l = l * 0.6f + flangerL.readAt(d) * 0.7f;
  r = r * 0.6f + flangerR.readAt(d) * 0.7f;
}

void FxUnit::doPhaser(float& l, float& r) {
  const float rate = clampf(param(0) > 0 ? param(0) : 0.4f, 0.02f, 5.f);
  const float depth = clampf(param(1) >= 0 ? param(1) : 0.6f, 0.f, 1.f);
  const float fb = clampf(param(2), 0.f, 0.9f);
  const int stages = (int)clampf(param(3) > 0 ? param(3) : 4, 2, 8);
  lfoPhase += rate / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  const float mod = 0.5f + 0.5f * std::sin(lfoPhase * (float)kTwoPi);
  const float cutoff = 250.0f + mod * depth * 2500.0f;
  // simple allpass chain approximation using first-order filters via biquad bandpass
  Biquad bp;
  bp.bandpass(sr, cutoff, 1.2f);
  float xl = l + lastInL * fb;
  float xr = r + lastInR * fb;
  for (int i = 0; i < stages; ++i) { xl = bp.process(xl); xr = bp.process(xr); }
  lastInL = xl; lastInR = xr;
  l = l * 0.5f + xl * 1.2f;
  r = r * 0.5f + xr * 1.2f;
}

void FxUnit::doDistortion(float& l, float& r) {
  const float drive = dbToGain(param(0) > 0 ? param(0) : 12.f);
  const float toneHz = clampf(param(1) > 0 ? param(1) : 4000.f, 200.f, 16000.f);
  const float out = dbToGain(param(2) < 0 ? param(2) : -3.f);
  if ((int)toneHz != (int)lastInL) { toneL.lowpass(sr, toneHz, 0.7); toneR = toneL; lastInL = toneHz; }
  distL.setCutoff(toneHz); distR.setCutoff(toneHz);
  distL.setResonance(0.15f); distR.setResonance(0.15f);
  l = distL.process(std::tanh(l * drive) * out);
  r = distR.process(std::tanh(r * drive) * out);
}

void FxUnit::doSaturation(float& l, float& r) {
  const float drive = dbToGain(param(0) > 0 ? param(0) : 6.f);
  const float toneHz = clampf(param(1) > 0 ? param(1) : 9000.f, 500.f, 20000.f);
  const float out = dbToGain(param(2) < 0 ? param(2) : 0.f);
  if (lastInL == 0) lastInL = -1;
  l = std::tanh(l * drive * 1.2f + 0.05f) * out;
  r = std::tanh(r * drive * 1.2f + 0.05f) * out;
  toneL.lowpass(sr, toneHz, 0.707);
  toneR = toneL;
  l = toneL.process(l); r = toneR.process(r);
}

void FxUnit::doStereoWidth(float& l, float& r) {
  const float width = clampf(param(0) >= 0 ? param(0) : 1.0f, 0.f, 2.f);
  const float monoFreq = clampf(param(1) > 0 ? param(1) : 120.f, 20.f, 500.f);
  float mid = (l + r) * 0.5f;
  float side = (l - r) * 0.5f;
  if ((int)monoFreq != (int)lastInL) { hpL.highpass(sr, monoFreq, 0.707); hpR = hpL; lastInL = monoFreq; }
  side = hpL.process(side);
  l = mid + side * width;
  r = mid - side * width;
}

void FxUnit::doTransient(float& l, float& r) {
  const float attack = clampf(param(0) >= -1 ? param(0) : 0.f, -1.f, 1.f);
  const float sustain = clampf(param(1) >= -1 ? param(1) : 0.f, -1.f, 1.f);
  const float det = std::max(std::fabs(l), std::fabs(r));
  const float fast = 1.0f - std::exp(-1.0f / (0.0005f * (float)sr));
  const float slow = 1.0f - std::exp(-1.0f / (0.02f * (float)sr));
  envL += (det - envL) * fast;
  envR += (det - envR) * slow;
  float diff = (envL - envR) / (envR + 1e-4f);
  float g = 1.0f + clampf(diff, -1.f, 1.f) * attack;
  g += clampf(1.0f - diff, 0.f, 2.f) * sustain * 0.3f;
  g = clampf(g, 0.2f, 3.0f);
  l *= g; r *= g;
}

void FxUnit::doDeEsser(float& l, float& r) {
  const float freq = clampf(param(0) > 0 ? param(0) : 6500.f, 2000.f, 12000.f);
  const float thresh = dbToGain(param(1) < 0 ? param(1) : -30.f);
  const float ratio = param(2) > 1 ? param(2) : 4.f;
  deessL.bandpass(sr, freq, 1.2f);
  deessR.bandpass(sr, freq, 1.2f);
  float sl = deessL.process(l);
  float sr2 = deessR.process(r);
  float det = std::max(std::fabs(sl), std::fabs(sr2));
  peakEnv += (det - peakEnv) * 0.01f;
  float gain = 1.0f;
  if (peakEnv > thresh) {
    float over = peakEnv / thresh;
    gain = 1.0f / std::pow(over, 1.0f - 1.0f / ratio);
  }
  l *= gain; r *= gain;
}

void FxUnit::doTremolo(float& l, float& r) {
  const float rate = clampf(param(0) > 0 ? param(0) : 4.0f, 0.1f, 20.f);
  const float depth = clampf(param(1) >= 0 ? param(1) : 0.5f, 0.f, 1.f);
  lfoPhase += rate / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  float mod = 1.0f - depth * 0.5f * (1.0f + std::sin(lfoPhase * (float)kTwoPi));
  l *= mod; r *= mod;
}

void FxUnit::doAutoPan(float& l, float& r) {
  const float rate = clampf(param(0) > 0 ? param(0) : 0.5f, 0.02f, 10.f);
  const float depth = clampf(param(1) >= 0 ? param(1) : 0.7f, 0.f, 1.f);
  lfoPhase += rate / (float)sr;
  if (lfoPhase > 1.0f) lfoPhase -= 1.0f;
  float p = std::sin(lfoPhase * (float)kTwoPi) * depth;
  float lg = std::sqrt(0.5f * (1.0f - p));
  float rg = std::sqrt(0.5f * (1.0f + p));
  l *= lg * 1.414f; r *= rg * 1.414f;
}

} // namespace faliz
