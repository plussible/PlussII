#pragma once

// Batch, group and instance normalization over [N,C,...], following torch.nn.functional. Differentiable, and built from
// Series operations, so they run wherever the input is.

#include <pluss/core.h>

#include <cstdint>

namespace pluss::ai {

// weight and bias, when defined, hold one value per channel and scale and shift the normalized result.

// Training normalizes each channel by the batch's own mean and variance and moves running_mean and running_var towards
// them by `momentum`; otherwise the running values are used and left as they are.
::pluss::Series batch_norm(const ::pluss::Series& input, ::pluss::Series& running_mean, ::pluss::Series& running_var,
                           const ::pluss::Series& weight = ::pluss::series::undefined(),
                           const ::pluss::Series& bias = ::pluss::series::undefined(), bool training = false,
                           double momentum = 0.1, double eps = 1e-5);

// Each sample on its own, over `groups` equal slices of its channels.
::pluss::Series group_norm(const ::pluss::Series& input, std::int64_t groups,
                           const ::pluss::Series& weight = ::pluss::series::undefined(),
                           const ::pluss::Series& bias = ::pluss::series::undefined(), double eps = 1e-5);

// Each channel of each sample on its own.
::pluss::Series instance_norm(const ::pluss::Series& input, const ::pluss::Series& weight = ::pluss::series::undefined(),
                              const ::pluss::Series& bias = ::pluss::series::undefined(), double eps = 1e-5);

}  // namespace pluss::ai
