// FALIZ STUDIO — audio I/O: AAudio (API 26+) with OpenSL ES fallback, plus capture.
#include <aaudio/AAudio.h>
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <android/log.h>
#include <atomic>
#include <cstring>
#include <mutex>
#include "engine.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "FalizAudio", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FalizAudio", __VA_ARGS__)

namespace faliz {
namespace audio {

void stopInput();

struct OutputState {
  AAudioStream* stream = nullptr;
  std::atomic<bool> active{false};
  int sampleRate = 48000;
  int frames = 0;
  int underruns = 0;
  bool aaFailed = false;
  // OpenSL fallback
  SLObjectItf engineObj = nullptr;
  SLEngineItf engine = nullptr;
  SLObjectItf mixObj = nullptr;
  SLObjectItf playerObj = nullptr;
  SLPlayItf player = nullptr;
  SLAndroidSimpleBufferQueueItf queue = nullptr;
  float* buffers[2] = {nullptr, nullptr};
  int bufFrames = 0;
  int curBuf = 0;
};

static OutputState gOut;
static AAudioStream* gIn = nullptr;
static std::atomic<bool> gInActive{false};
static std::mutex gMutex;

static aaudio_data_callback_result_t aaudioOutput(AAudioStream*, void* userData, void* audioData,
                                                  int32_t numFrames) {
  OutputState* st = (OutputState*)userData;
  float* out = (float*)audioData;
  auto& engine = Engine::instance();
  const int cap = 2048;
  static thread_local float l[2048], r[2048];
  if (numFrames > cap) numFrames = cap;
  engine.process(l, r, numFrames);
  if (out) {
    for (int i = 0; i < numFrames; ++i) {
      out[i * 2] = l[i];
      out[i * 2 + 1] = r[i];
    }
  }
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static int gInChannels = 1;

static aaudio_data_callback_result_t aaudioInput(AAudioStream*, void*, void* audioData,
                                                 int32_t numFrames) {
  auto& engine = Engine::instance();
  float* in = (float*)audioData;
  if (in) engine.pushInput(in, numFrames, gInChannels);
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static bool startAaudio(int sampleRate, int blockFrames) {
  AAudioStreamBuilder* b = nullptr;
  if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
  AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(b, 2);
  AAudioStreamBuilder_setSampleRate(b, sampleRate);
  AAudioStreamBuilder_setFramesPerDataCallback(b, blockFrames);
  AAudioStreamBuilder_setDataCallback(b, aaudioOutput, &gOut);
  AAudioStream* stream = nullptr;
  aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream);
  AAudioStreamBuilder_delete(b);
  if (r != AAUDIO_OK || !stream) {
    LOGE("AAudio open failed: %s", AAudio_convertResultToText(r));
    return false;
  }
  int sr = AAudioStream_getSampleRate(stream);
  gOut.sampleRate = sr;
  int ch = AAudioStream_getChannelCount(stream);
  if (ch != 2) {
    LOGE("AAudio returned %d channels (expected 2)", ch);
    AAudioStream_close(stream);
    return false;
  }
  r = AAudioStream_requestStart(stream);
  if (r != AAUDIO_OK) {
    LOGE("AAudio start failed: %s", AAudio_convertResultToText(r));
    AAudioStream_close(stream);
    return false;
  }
  gOut.stream = stream;
  gOut.active.store(true);
  LOGI("AAudio running at %d Hz, %d frames", sr, blockFrames);
  return true;
}

// ---- OpenSL ES fallback ----
static void openslCallback(SLAndroidSimpleBufferQueueItf, void* ctx) {
  auto* st = (OutputState*)ctx;
  if (!st->active.load()) return;
  int frames = st->bufFrames;
  float* interleaved = st->buffers[st->curBuf];
  auto& engine = Engine::instance();
  static thread_local float l[2048], r[2048];
  if (frames > 2048) frames = 2048;
  engine.process(l, r, frames);
  for (int i = 0; i < frames; ++i) {
    interleaved[i * 2] = l[i];
    interleaved[i * 2 + 1] = r[i];
  }
  (*st->queue)->Enqueue(st->queue, interleaved, (SLuint32)(frames * 2 * sizeof(float)));
  st->curBuf ^= 1;
}

static bool startOpensl(int sampleRate, int blockFrames) {
  if (slCreateEngine(&gOut.engineObj, 0, nullptr, 0, nullptr, nullptr) != SL_RESULT_SUCCESS)
    return false;
  (*gOut.engineObj)->Realize(gOut.engineObj, SL_BOOLEAN_FALSE);
  (*gOut.engineObj)->GetInterface(gOut.engineObj, SL_IID_ENGINE, &gOut.engine);
  (*gOut.engine)->CreateOutputMix(gOut.engine, &gOut.mixObj, 0, nullptr, nullptr);
  (*gOut.mixObj)->Realize(gOut.mixObj, SL_BOOLEAN_FALSE);

  SLDataLocator_AndroidSimpleBufferQueue loc = {SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, 2};
  SLDataFormat_PCM fmt = {SL_DATAFORMAT_PCM, 2, SL_SAMPLINGRATE_48,
                          SL_PCMSAMPLEFORMAT_FIXED_16, SL_PCMSAMPLEFORMAT_FIXED_16,
                          SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT,
                          SL_BYTEORDER_LITTLEENDIAN};
  fmt.samplesPerSec = (SLuint32)sampleRate * 1000;
  SLDataSource src = {&loc, &fmt};
  SLDataLocator_OutputMix outLoc = {SL_DATALOCATOR_OUTPUTMIX, gOut.mixObj};
  SLDataSink sink = {&outLoc, nullptr};
  const SLInterfaceID ids[] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
  const SLboolean req[] = {SL_BOOLEAN_TRUE};
  if ((*gOut.engine)->CreateAudioPlayer(gOut.engine, &gOut.playerObj, &src, &sink, 1, ids, req) !=
      SL_RESULT_SUCCESS)
    return false;
  (*gOut.playerObj)->Realize(gOut.playerObj, SL_BOOLEAN_FALSE);
  (*gOut.playerObj)->GetInterface(gOut.playerObj, SL_IID_PLAY, &gOut.player);
  (*gOut.playerObj)->GetInterface(gOut.playerObj, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &gOut.queue);
  gOut.bufFrames = blockFrames;
  gOut.buffers[0] = new float[blockFrames * 2 * 2];
  gOut.buffers[1] = gOut.buffers[0] + blockFrames * 2;
  std::memset(gOut.buffers[0], 0, sizeof(float) * blockFrames * 4);
  (*gOut.queue)->RegisterCallback(gOut.queue, openslCallback, &gOut);
  gOut.active.store(true);
  (*gOut.queue)->Enqueue(gOut.queue, gOut.buffers[0], blockFrames * 2 * sizeof(float));
  (*gOut.queue)->Enqueue(gOut.queue, gOut.buffers[1], blockFrames * 2 * sizeof(float));
  (*gOut.player)->SetPlayState(gOut.player, SL_PLAYSTATE_PLAYING);
  LOGI("OpenSL ES running at %d Hz, %d frames", sampleRate, blockFrames);
  return true;
}

int start(int sampleRate, int blockFrames) {
  std::lock_guard<std::mutex> lk(gMutex);
  if (gOut.active.load()) return 0;
  gOut.sampleRate = sampleRate;
  if (startAaudio(sampleRate, blockFrames)) return 0;
  gOut.aaFailed = true;
  if (startOpensl(sampleRate, blockFrames)) return 0;
  return -1;
}

void stop() {
  std::lock_guard<std::mutex> lk(gMutex);
  gOut.active.store(false);
  if (gOut.stream) {
    AAudioStream_requestStop(gOut.stream);
    AAudioStream_close(gOut.stream);
    gOut.stream = nullptr;
  }
  if (gOut.player) {
    (*gOut.player)->SetPlayState(gOut.player, SL_PLAYSTATE_STOPPED);
    gOut.player = nullptr;
  }
  if (gOut.playerObj) { (*gOut.playerObj)->Destroy(gOut.playerObj); gOut.playerObj = nullptr; }
  if (gOut.mixObj) { (*gOut.mixObj)->Destroy(gOut.mixObj); gOut.mixObj = nullptr; }
  if (gOut.engineObj) { (*gOut.engineObj)->Destroy(gOut.engineObj); gOut.engineObj = nullptr; }
  delete[] gOut.buffers[0];
  gOut.buffers[0] = gOut.buffers[1] = nullptr;
  gOut.queue = nullptr;
  stopInput();
}

bool running() { return gOut.active.load(); }

int inputStart(int sampleRate) {
  std::lock_guard<std::mutex> lk(gMutex);
  if (gInActive.load()) return 0;
  AAudioStreamBuilder* b = nullptr;
  if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return -1;
  AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_INPUT);
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(b, 1);
  AAudioStreamBuilder_setSampleRate(b, sampleRate);
  AAudioStreamBuilder_setDataCallback(b, aaudioInput, nullptr);
  AAudioStream* stream = nullptr;
  aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream);
  AAudioStreamBuilder_delete(b);
  if (r != AAUDIO_OK || !stream) {
    LOGE("AAudio input open failed");
    return -1;
  }
  r = AAudioStream_requestStart(stream);
  if (r != AAUDIO_OK) { AAudioStream_close(stream); return -1; }
  gIn = stream;
  gInChannels = AAudioStream_getChannelCount(stream);
  if (gInChannels < 1) gInChannels = 1;
  gInActive.store(true);
  return 0;
}

void stopInput() {
  std::lock_guard<std::mutex> lk(gMutex);
  if (gIn) {
    AAudioStream_requestStop(gIn);
    AAudioStream_close(gIn);
    gIn = nullptr;
  }
  gInActive.store(false);
}

bool inputRunning() { return gInActive.load(); }
int outputSampleRate() { return gOut.sampleRate; }
int underruns() { return gOut.underruns; }
bool usingAaudio() { return !gOut.aaFailed && gOut.stream != nullptr; }

} // namespace audio
} // namespace faliz
