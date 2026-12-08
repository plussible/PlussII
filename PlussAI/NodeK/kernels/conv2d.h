#pragma once

// 2-D convolution of Float32 and Float64 Series on the CPU, with its gradient.

#include <pluss/core.h>

#include <array>
#include <cstdint>

namespace pluss::ai::detail::conv {

struct Geometry2d {
  std::array<std::int64_t, 2> stride{1, 1};
  std::array<std::int64_t, 2> padding{0, 0};
  std::array<std::int64_t, 2> dilation{1, 1};
  std::int64_t groups = 1;
};

// input [N,C,H,W], weight [O,C/groups,kh,kw], bias [O] or undefined, all of one dtype on the CPU, with shapes already
// checked. Records the gradient when the tape does.
::pluss::Series cpu_conv2d(const ::pluss::Series& input, const ::pluss::Series& weight, const ::pluss::Series& bias,
                           const Geometry2d& geometry);

// The transpose of that convolution: input [N,I,h,w] and weight [I,O/groups,kh,kw] give [N,O,height,width], where a
// [height, width] input is what the convolution with this weight and geometry takes to [h, w]. Records the gradient. A
// CUDA Series is computed on the CPU, with the usual warning.
::pluss::Series cpu_conv_transpose2d(const ::pluss::Series& input, const ::pluss::Series& weight,
                                     std::array<std::int64_t, 2> size, const Geometry2d& geometry);

// The same on whatever platform the inputs are on, for the GPUs without a kernel of their own.
::pluss::Series matrix_conv_transpose2d(const ::pluss::Series& input, const ::pluss::Series& weight,
                                        std::array<std::int64_t, 2> size, const Geometry2d& geometry);

}  // namespace pluss::ai::detail::conv
