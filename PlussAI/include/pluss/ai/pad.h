#pragma once

// Padding the last two dimensions (height and width) of a Series. Differentiable, and follows torch.nn.functional.pad.

#include <pluss/core.h>

#include <array>
#include <cstdint>

namespace pluss::ai {

enum class PadMode { Constant, Reflect, Replicate, Circular };

// Pads the last two dimensions by {left, right, top, bottom}; a negative amount removes that many instead.
// value is what PadMode::Constant puts in the new places.
::pluss::Series pad(const ::pluss::Series& input, std::array<std::int64_t, 4> padding,
                    PadMode mode = PadMode::Constant, double value = 0.0);

}  // namespace pluss::ai
