#pragma once

// What a sound file holds.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

// A waveform, [channels, samples], and how many samples of it make one second.
struct Audio {
  ::pluss::Series waveform;
  std::int64_t sample_rate = 0;
};

// How the samples are stored in a file. Same keeps the waveform's own type: UInt8, Int16, Int32, Float32 or Float64
// (half floats are written as Float32).
enum class Encoding { Same, Pcm8, Pcm16, Pcm24, Pcm32, Float32, Float64 };

// What a WAV file holds, without reading its samples.
struct AudioInfo {
  std::int64_t sample_rate = 0;
  std::int64_t channels = 0;
  std::int64_t samples = 0;  // per channel
  Encoding encoding = Encoding::Same;
};

}  // namespace pluss::ai::audible
