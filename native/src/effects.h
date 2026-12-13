// FALIZ STUDIO — built-in effects rack. All processing is stereo, real-time safe.
#pragma once
#include "dsp.h"
#include <vector>
#include <cstring>

namespace faliz {

struct FxUnit {
  int type = 0;
  bool enabled = true;
  float params[9] = {0,0,0,0,0,0,0,0,1.0f}; // P0..P7, mix at 8
  double sr = 48000.0;

  // state
  Biquad eqLowL, eqLowR, eqMidL, eqMidR, eqHighL, eqHighR;
  Biquad toneL, toneR;
  Biquad deessL, deessR;
  Biquad hpL, hpR;
  LadderFilter distL, distR;
  float envL = 0, envR = 0;
  float gainL = 1, gainR = 1;
  float gateEnvL = 0, gateEnvR = 0;
  float gateHoldL = 0, gateHoldR = 0;
  float peakEnv = 0;
  float limGain = 1, limTarget = 1;
  DelayLine delayL, delayR, preL, preR;
  DelayLine chorusL, chorusR;
  DelayLine flangerL, flangerR;
  DelayLine apL[8], apR[8];
  float phaserPhase = 0;
  float lfoPhase = 0;
  float reverbCombL[8] = {0}, reverbCombR[8] = {0};
  float combLP_L[8] = {0}, combLP_R[8] = {0};
  int combIdxL[8] = {0}, combIdxR[8] = {0};
  std::vector<float> combBufL[8], combBufR[8];
  std::vector<float> apBufL[4], apBufR[4];
  int apIdxL[4] = {0}, apIdxR[4] = {0};
  float reverbInit = 0;
  float lastInL = 0, lastInR = 0;
  float sidechainGain = 1.0f;

  void init(double sampleRate);            // shared state, no large buffers
  void prepare(double sampleRate, int fxType); // allocates only what this type needs
  void reset();
  void process(float& l, float& r);
  void processBuffer(float* l, float* r, int frames);
  float param(int i) const { return (i >= 0 && i < 9) ? params[i] : 0.0f; }

 private:
  void doEq(float& l, float& r);
  void doCompressor(float& l, float& r);
  void doLimiter(float& l, float& r);
  void doGate(float& l, float& r);
  void doReverb(float& l, float& r);
  void doDelay(float& l, float& r);
  void doChorus(float& l, float& r);
  void doFlanger(float& l, float& r);
  void doPhaser(float& l, float& r);
  void doDistortion(float& l, float& r);
  void doSaturation(float& l, float& r);
  void doStereoWidth(float& l, float& r);
  void doTransient(float& l, float& r);
  void doDeEsser(float& l, float& r);
  void doTremolo(float& l, float& r);
  void doAutoPan(float& l, float& r);
  void updateFilters();
  double sr_ = 48000.0;
  float lastEq0 = -999, lastEq2 = -999, lastEq5 = -999;
};

} // namespace faliz
