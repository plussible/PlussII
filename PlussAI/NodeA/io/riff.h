#pragma once

// The pieces of the WAV (RIFF) format that reading and writing share.

#include "pluss/ai/audible/io/audio.h"

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace pluss::ai::audible::detail {

// The format codes of a WAV "fmt " chunk. Extensible files name the real one in their sub-format.
inline constexpr std::uint16_t kPcm = 1;
inline constexpr std::uint16_t kIeeeFloat = 3;
inline constexpr std::uint16_t kExtensible = 0xFFFE;
inline constexpr std::int64_t kHeaderBytes = 12;   // "RIFF", size, "WAVE"
inline constexpr std::int64_t kChunkBytes = 8;     // id, size
inline constexpr std::int64_t kFormatBytes = 16;   // the fields every format chunk has
inline constexpr std::int64_t kSubFormatAt = 24;   // where an extensible format chunk names its real format

template <class T>
[[nodiscard]] T read_as(const char* at) {
  T value;
  std::memcpy(&value, at, sizeof(T));  // WAV is little-endian, as are the platforms PlussII runs on
  return value;
}

template <class T>
void put(std::vector<char>& out, T value) {
  const auto at = out.size();
  out.resize(at + sizeof(T));
  std::memcpy(out.data() + at, &value, sizeof(T));
}

[[nodiscard]] inline std::int64_t bytes_of(Encoding e) {
  switch (e) {
    case Encoding::Pcm8: return 1;
    case Encoding::Pcm16: return 2;
    case Encoding::Pcm24: return 3;
    case Encoding::Pcm32:
    case Encoding::Float32: return 4;
    default: return 8;
  }
}

struct Layout {
  AudioInfo info;
  std::int64_t data_at = 0;
};

// Walks the chunks of an open file up to the samples.
[[nodiscard]] Layout layout_of(std::ifstream& file, const std::string& path);

}  // namespace pluss::ai::audible::detail
