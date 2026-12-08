#pragma once

// Resizing the last two dimensions (height and width) of a Series. Differentiable, and follows
// torch.nn.functional.interpolate value for value.

#include <pluss/core.h>

#include <array>
#include <cstdint>

namespace pluss::ai {

enum class InterpolationMode { Nearest, NearestExact, Bilinear, Bicubic };

struct InterpolateOptions {
  InterpolationMode mode = InterpolationMode::Nearest;
  bool align_corners = false;  // bilinear and bicubic: map the corner pixels of the input onto those of the output
  bool antialias = false;      // bilinear and bicubic: widen the filter when shrinking
};

// input is [N, C, H, W] and size is {height, width} of the result. Float32 and Float64 values are differentiable;
// UInt8 values are resampled with integer weights and rounded.
::pluss::Series interpolate(const ::pluss::Series& input, std::array<std::int64_t, 2> size,
                            InterpolateOptions options = {});

}  // namespace pluss::ai
