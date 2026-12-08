#pragma once

// Reading an image at positions of your choosing, following torch.nn.functional.grid_sample. Differentiable in the image
// and in the positions, built from Series operations, so it runs wherever the input is.

#include <pluss/ai/interpolate.h>
#include <pluss/core.h>

namespace pluss::ai {

enum class SamplePadding {
  Zeros,  // outside the image is zero
  Border  // outside the image repeats its edge
};

struct SampleOptions {
  InterpolationMode mode = InterpolationMode::Bilinear;  // Bilinear or Nearest
  SamplePadding padding = SamplePadding::Zeros;
  bool align_corners = false;  // true: -1 and 1 are the centres of the outermost pixels, not their outer edges
};

// input [N,C,H,W] and grid [N,h,w,2] give [N,C,h,w]. Each pair in the grid is (x, y) in -1..1 across the input.
::pluss::Series grid_sample(const ::pluss::Series& input, const ::pluss::Series& grid, const SampleOptions& options = {});

}  // namespace pluss::ai
