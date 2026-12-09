#pragma once

// Changing pitch without changing duration.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

struct PitchOptions {
  std::int64_t bins_per_octave = 12;  // 12: `steps` are semitones
  std::int64_t n_fft = 512;
  std::int64_t win_length = 0;  // 0: n_fft
  std::int64_t hop_length = 0;  // 0: a quarter of n_fft
};

::pluss::Series pitch_shift(const ::pluss::Series& waveform, std::int64_t sample_rate, std::int64_t steps,
                            const PitchOptions& options = {});

}  // namespace pluss::ai::audible
