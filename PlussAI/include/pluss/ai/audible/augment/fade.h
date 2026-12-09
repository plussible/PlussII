#pragma once

// Fading in and out.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai::audible {

enum class FadeShape { Linear, Exponential, Logarithmic, QuarterSine, HalfSine };

struct FadeOptions {
  std::int64_t in_samples = 0;
  std::int64_t out_samples = 0;
  FadeShape shape = FadeShape::Linear;
};

::pluss::Series fade(const ::pluss::Series& waveform, const FadeOptions& options);

}  // namespace pluss::ai::audible
