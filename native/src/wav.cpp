// FALIZ STUDIO — WAV implementation. No third-party code.
#include "wav.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace faliz {

static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static void wr32(std::vector<uint8_t>& v, uint32_t x) { for (int i = 0; i < 4; ++i) v.push_back((uint8_t)((x >> (8 * i)) & 0xFF)); }
static void wr16(std::vector<uint8_t>& v, uint16_t x) { v.push_back((uint8_t)(x & 0xFF)); v.push_back((uint8_t)((x >> 8) & 0xFF)); }

bool wavReadHeader(const std::string& path, WavInfo& info) {
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) return false;
  uint8_t hdr[12];
  if (fread(hdr, 1, 12, f) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
    fclose(f); return false;
  }
  bool gotFmt = false;
  while (true) {
    uint8_t ch[8];
    if (fread(ch, 1, 8, f) != 8) break;
    uint32_t size = rd32(ch + 4);
    if (memcmp(ch, "fmt ", 4) == 0) {
      std::vector<uint8_t> b(size);
      if (fread(b.data(), 1, size, f) != size) break;
      if (size >= 16) {
        info.channels = rd16(b.data() + 2);
        info.sampleRate = (int)rd32(b.data() + 4);
        info.bitDepth = rd16(b.data() + 14);
        gotFmt = true;
      }
    } else if (memcmp(ch, "data", 4) == 0) {
      info.frames = size / ((info.channels > 0 ? info.channels : 2) * (info.bitDepth > 0 ? info.bitDepth / 8 : 2));
      fclose(f); return gotFmt;
    } else {
      fseek(f, (long)size + (size & 1), SEEK_CUR);
    }
  }
  fclose(f);
  return gotFmt;
}

bool wavRead(const std::string& path, std::vector<float>& out, WavInfo& info, std::string* error) {
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) { if (error) *error = "cannot open file"; return false; }
  uint8_t hdr[12];
  if (fread(hdr, 1, 12, f) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
    fclose(f); if (error) *error = "not a RIFF/WAVE file"; return false;
  }
  int format = 1; int channels = 2, sr = 48000, bits = 16;
  std::vector<uint8_t> data;
  bool gotFmt = false;
  while (true) {
    uint8_t ch[8];
    if (fread(ch, 1, 8, f) != 8) break;
    uint32_t size = rd32(ch + 4);
    if (memcmp(ch, "fmt ", 4) == 0) {
      std::vector<uint8_t> b(size);
      if (fread(b.data(), 1, size, f) != size) break;
      if (size >= 16) {
        format = rd16(b.data());
        channels = rd16(b.data() + 2);
        sr = (int)rd32(b.data() + 4);
        bits = rd16(b.data() + 14);
        if (format == 0xFFFE && size >= 40) format = rd16(b.data() + 24); // extensible subformat
        gotFmt = true;
      }
    } else if (memcmp(ch, "data", 4) == 0) {
      data.resize(size);
      size_t got = fread(data.data(), 1, size, f);
      data.resize(got);
      break;
    } else {
      fseek(f, (long)size + (size & 1), SEEK_CUR);
    }
  }
  fclose(f);
  if (!gotFmt || channels <= 0 || sr <= 0) { if (error) *error = "invalid fmt chunk"; return false; }

  const int bytes = bits / 8;
  if (bytes <= 0 || channels > 8) { if (error) *error = "unsupported channel/bit depth"; return false; }
  const size_t frames = data.size() / (size_t)(bytes * channels);
  out.assign(frames * 2, 0.0f);

  for (size_t i = 0; i < frames; ++i) {
    for (int c = 0; c < channels && c < 2; ++c) {
      const uint8_t* p = data.data() + (i * channels + c) * bytes;
      float v = 0.0f;
      if (format == 3 && bits == 32) {
        float fv; memcpy(&fv, p, 4); v = fv;
      } else if (bits == 16) {
        v = (int16_t)rd16(p) / 32768.0f;
      } else if (bits == 24) {
        int32_t s = (p[0] | (p[1] << 8) | (p[2] << 16));
        if (s & 0x800000) s |= ~0xFFFFFF;
        v = (float)(s / 8388608.0);
      } else if (bits == 32) {
        v = (float)((int32_t)rd32(p) / 2147483648.0);
      } else if (bits == 8) {
        v = ((int)p[0] - 128) / 128.0f;
      }
      if (channels == 1) { out[i * 2] = out[i * 2 + 1] = v; }
      else out[i * 2 + c] = v;
    }
  }
  info.channels = channels; info.sampleRate = sr; info.bitDepth = bits; info.frames = frames;
  return true;
}

static void encodeSample(std::vector<uint8_t>& out, float v, int bits) {
  v = std::max(-1.0f, std::min(1.0f, v));
  if (bits == 16) {
    int16_t s = (int16_t)std::lrint(v * 32767.0f);
    wr16(out, (uint16_t)s);
  } else if (bits == 24) {
    int32_t s = (int32_t)std::lrint((double)v * 8388607.0);
    out.push_back((uint8_t)(s & 0xFF));
    out.push_back((uint8_t)((s >> 8) & 0xFF));
    out.push_back((uint8_t)((s >> 16) & 0xFF));
  } else {
    uint32_t u;
    float f = v;
    memcpy(&u, &f, 4);
    wr32(out, u);
  }
}

bool wavWrite(const std::string& path, const std::vector<float>& in, int channels, int sampleRate,
              int bitDepth, std::string* error) {
  if (channels != 1 && channels != 2) { if (error) *error = "channels must be 1 or 2"; return false; }
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) { if (error) *error = "cannot create file"; return false; }
  const size_t frames = in.size() / channels;
  const int bytes = bitDepth / 8;
  const uint32_t dataSize = (uint32_t)(frames * channels * bytes);

  std::vector<uint8_t> h;
  h.insert(h.end(), {'R', 'I', 'F', 'F'});
  wr32(h, 36 + dataSize);
  h.insert(h.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
  wr32(h, 16);
  wr16(h, (bitDepth == 32) ? 3 : 1);
  wr16(h, (uint16_t)channels);
  wr32(h, (uint32_t)sampleRate);
  wr32(h, (uint32_t)(sampleRate * channels * bytes));
  wr16(h, (uint16_t)(channels * bytes));
  wr16(h, (uint16_t)bitDepth);
  h.insert(h.end(), {'d', 'a', 't', 'a'});
  wr32(h, dataSize);
  if (fwrite(h.data(), 1, h.size(), f) != h.size()) { fclose(f); if (error) *error = "write failed"; return false; }

  std::vector<uint8_t> block;
  block.reserve(1 << 16);
  for (size_t i = 0; i < frames * (size_t)channels; ++i) {
    encodeSample(block, in[i], bitDepth);
    if (block.size() >= (1 << 15)) {
      if (fwrite(block.data(), 1, block.size(), f) != block.size()) { fclose(f); if (error) *error = "write failed"; return false; }
      block.clear();
    }
  }
  if (!block.empty()) fwrite(block.data(), 1, block.size(), f);
  fclose(f);
  return true;
}

bool WavStreamWriter::open(const std::string& path, int channels, int sampleRate, int bitDepth) {
  close();
  if (channels != 1 && channels != 2) return false;
  if (bitDepth != 16 && bitDepth != 24 && bitDepth != 32) bitDepth = 16;
  file_ = fopen(path.c_str(), "wb");
  if (!file_) return false;
  path_ = path; channels_ = channels; sampleRate_ = sampleRate; bitDepth_ = bitDepth; frames_ = 0;
  uint8_t zero[44] = {0};
  fwrite(zero, 1, 44, file_);
  return true;
}

bool WavStreamWriter::writeFrames(const float* interleaved, size_t frames) {
  if (!file_) return false;
  scratch_.clear();
  scratch_.reserve(frames * channels_ * (bitDepth_ / 8));
  for (size_t i = 0; i < frames * (size_t)channels_; ++i) encodeSample(scratch_, interleaved[i], bitDepth_);
  if (!scratch_.empty() && fwrite(scratch_.data(), 1, scratch_.size(), file_) != scratch_.size()) return false;
  frames_ += frames;
  return true;
}

void WavStreamWriter::close() {
  if (!file_) return;
  FILE* f = file_;
  const uint32_t dataSize = (uint32_t)(frames_ * channels_ * (bitDepth_ / 8));
  std::vector<uint8_t> h;
  h.insert(h.end(), {'R', 'I', 'F', 'F'});
  wr32(h, 36 + dataSize);
  h.insert(h.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
  wr32(h, 16);
  wr16(h, (bitDepth_ == 32) ? 3 : 1);
  wr16(h, (uint16_t)channels_);
  wr32(h, (uint32_t)sampleRate_);
  wr32(h, (uint32_t)(sampleRate_ * channels_ * (bitDepth_ / 8)));
  wr16(h, (uint16_t)(channels_ * (bitDepth_ / 8)));
  wr16(h, (uint16_t)bitDepth_);
  h.insert(h.end(), {'d', 'a', 't', 'a'});
  wr32(h, dataSize);
  fseek(f, 0, SEEK_SET);
  fwrite(h.data(), 1, h.size(), f);
  fclose(f);
  file_ = nullptr;
}

} // namespace faliz
