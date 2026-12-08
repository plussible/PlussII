#pragma once

// One pass along an axis, the only compute that resampling and padding need on any backend. A Series is read as
// [outer, in, inner] and written as [outer, taps.out, inner]; source and target are contiguous, of the same dtype, and
// on the same platform.

#include "cuda/axis_pass_cuda.h"
#include "resample_taps.h"

#include "CodeM/core/Series.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace pluss::ai::detail::plane {

// target[o, i, k] = sum over the taps of i of source[o, index, k] * weight, for Float32, Float64, and (with integer
// weights, rounded) UInt8.
void weigh_axis(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const Taps<float>& taps);
void weigh_axis(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const Taps<double>& taps);
void weigh_axis(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const FixedTaps& taps);

// target[o, i, k] = source[o, taps.index of i, k] for values of any dtype, and `fill` (one element's bytes) where i has
// no tap.
void copy_axis(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const Taps<float>& taps,
               const std::byte* fill);

// The two passes of a separable operation over the last two dimensions of [N,C,H,W]: along the width, then along the
// height (either may be null, to skip it). Differentiable: the gradient is the same passes with the taps transposed, in
// reverse order. `name` is what the tape calls it.
::pluss::Series weigh_plane(const ::pluss::Series& input, std::shared_ptr<const Taps<float>> across,
                            std::shared_ptr<const Taps<float>> down, const char* name);
::pluss::Series weigh_plane(const ::pluss::Series& input, std::shared_ptr<const Taps<double>> across,
                            std::shared_ptr<const Taps<double>> down, const char* name);

// target[o, i, k] = the largest source[o, index, k] over the taps of i (the first of equals; a NaN wins), and
// arg[o, i, k] = that index. Where i has no tap: minus infinity and -1. Float32 and Float64; arg is Int32.
void max_axis(const ::pluss::Series& source, ::pluss::Series& target, ::pluss::Series& arg, Axis axis,
              const Taps<float>& taps);
// The gradient of max_axis. `source` is [outer, axis.in, inner] on the output side of that pass and `back` its taps
// transposed: target[o, j, k] = sum of source[o, i, k] over the i in back's taps of j with arg[o, i, k] == j.
void collect_axis(const ::pluss::Series& source, const ::pluss::Series& arg, ::pluss::Series& target, Axis axis,
                  const Taps<float>& back);

// The backends. Each takes the same arguments as the front above; FixedTaps arrive with their precision.
namespace cpu {
template <class W>
void weigh(const void* source, void* target, Axis axis, const Taps<W>& taps, int precision);
void copy(const std::byte* source, std::byte* target, Axis axis, const Taps<float>& taps, std::size_t item,
          const std::byte* fill);
template <class T>
void max(const T* source, T* target, std::int32_t* arg, Axis axis, const Taps<float>& taps);
template <class T>
void collect(const T* source, const std::int32_t* arg, T* target, Axis axis, const Taps<float>& back);
}  // namespace cpu

namespace mps {
template <class W>
void weigh(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const Taps<W>& taps, int precision);
void copy(const ::pluss::Series& source, ::pluss::Series& target, Axis axis, const Taps<float>& taps,
          const std::byte* fill);
void max(const ::pluss::Series& source, ::pluss::Series& target, ::pluss::Series& arg, Axis axis,
         const Taps<float>& taps);
void collect(const ::pluss::Series& source, const ::pluss::Series& arg, ::pluss::Series& target, Axis axis,
             const Taps<float>& back);

// Both axes of [planes, in_h, in_w] in one pass, into [planes, down.out, across.out]. `grouped` shares the window of
// each output among the threads of a group, for large windows. Float32; `arg` is the position in the plane.
void weigh_window(const ::pluss::Series& source, ::pluss::Series& target, std::int64_t in_h, std::int64_t in_w,
                  const Taps<float>& down, const Taps<float>& across, bool grouped);
void max_window(const ::pluss::Series& source, ::pluss::Series& target, ::pluss::Series& arg, std::int64_t in_h,
                std::int64_t in_w, const Taps<float>& down, const Taps<float>& across, bool grouped);
// The gradient of max_window: source and arg are [planes, out_h, out_w] of that pass, down and across its taps
// transposed.
void collect_window(const ::pluss::Series& source, const ::pluss::Series& arg, ::pluss::Series& target,
                    std::int64_t out_h, std::int64_t out_w, const Taps<float>& down, const Taps<float>& across);
// target[p, i, j] = source[p, down's index of i, across's index of j], or `fill` where either has no tap.
void copy_window(const ::pluss::Series& source, ::pluss::Series& target, std::int64_t in_h, std::int64_t in_w,
                 const Taps<float>& down, const Taps<float>& across, const std::byte* fill);
}  // namespace mps

// How the Metal passes are chosen for a window of widest down x across taps: one thread for each output up to the first
// size, a thread group for each from the second, and two passes along the axes in between.
constexpr std::int64_t kOneThreadWindow = 64;
constexpr std::int64_t kGroupedWindow = 256;

}  // namespace pluss::ai::detail::plane
