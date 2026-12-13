#pragma once
namespace faliz {
namespace audio {
int start(int sampleRate, int blockFrames);
void stop();
bool running();
int inputStart(int sampleRate);
void stopInput();
bool inputRunning();
int outputSampleRate();
int underruns();
bool usingAaudio();
}  // namespace audio
}  // namespace faliz
