// FALIZ STUDIO — WAV file I/O (PCM16/24/32f read, PCM16/24/32f write).
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace faliz {

struct WavInfo {
  int channels = 2;
  int sampleRate = 48000;
  int bitDepth = 16;
  size_t frames = 0;
};

bool wavRead(const std::string& path, std::vector<float>& interleavedStereo, WavInfo& info,
             std::string* error);
bool wavWrite(const std::string& path, const std::vector<float>& interleaved, int channels,
              int sampleRate, int bitDepth, std::string* error);
bool wavReadHeader(const std::string& path, WavInfo& info);

// Streaming writer used for recording (append frames, finalize header on close).
class WavStreamWriter {
 public:
  bool open(const std::string& path, int channels, int sampleRate, int bitDepth);
  bool writeFrames(const float* interleaved, size_t frames);
  void close();
  bool isOpen() const { return file_ != nullptr; }
  std::string path() const { return path_; }
  size_t framesWritten() const { return frames_; }
 private:
  FILE* file_ = nullptr;
  std::string path_;
  int channels_ = 2, sampleRate_ = 48000, bitDepth_ = 16;
  size_t frames_ = 0;
  std::vector<uint8_t> scratch_;
};

} // namespace faliz
