#pragma once

#include <pluss/core.h>

#include "conv2d.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace pluss::ai::kernels::mps {

// 2-D convolution on the Apple GPU, with its gradient; the arguments are those of detail::conv::cpu_conv2d, Float32 only.
Series conv2d(const Series& input, const Series& weight, const Series& bias, const detail::conv::Geometry2d& geometry);

// detail::conv::cpu_conv_transpose2d on the Apple GPU, Float32 only.
Series conv_transpose2d(const Series& input, const Series& weight, std::array<std::int64_t, 2> size,
                        const detail::conv::Geometry2d& geometry);

bool conv3d_route_enabled() noexcept;
bool conv3d_route_strict() noexcept;
bool conv3d_route_ready() noexcept;
std::uint64_t conv3d_native_call_count() noexcept;

bool supports_conv3d(const Series& input,
                     const Series& weight,
                     const Series& bias,
                     std::array<std::int64_t, 3> stride,
                     std::array<std::int64_t, 3> padding,
                     std::array<std::int64_t, 3> dilation,
                     std::int64_t groups,
                     bool require_backward,
                     std::string* reason = nullptr) noexcept;

std::optional<Series> try_conv3d(const Series& input,
                                 const Series& weight,
                                 const Series& bias,
                                 std::array<std::int64_t, 3> stride,
                                 std::array<std::int64_t, 3> padding,
                                 std::array<std::int64_t, 3> dilation,
                                 std::int64_t groups,
                                 bool require_backward);

} // namespace pluss::ai::kernels::mps
