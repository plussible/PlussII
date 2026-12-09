#pragma once

// The pitch of a voice over time, from the normalised cross-correlation.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

struct PitchSearch {
  double frame_seconds = 0.01;
  std::int64_t smoothing = 30;  // frames in the running median
  std::int64_t low_hz = 85;
  std::int64_t high_hz = 3400;
};

// [..., samples] to [..., frames] of frequencies in hertz.
::pluss::Series detect_pitch(const ::pluss::Series& waveform, std::int64_t sample_rate, const PitchSearch& search = {});

}  // namespace pluss::ai::audible
