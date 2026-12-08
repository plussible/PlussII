#pragma once

// 2-D pooling over [N,C,H,W]. Differentiable, and follows torch.nn.functional. Float32 and Float64, on whichever
// platform holds the input.

#include <pluss/core.h>

#include <array>
#include <cstdint>
#include <optional>

namespace pluss::ai {

struct PoolOptions {
  std::array<std::int64_t, 2> kernel{2, 2};
  std::array<std::int64_t, 2> stride{0, 0};  // 0: the kernel size
  std::array<std::int64_t, 2> padding{0, 0};  // at most half the window
  std::array<std::int64_t, 2> dilation{1, 1};  // max pooling only
  bool ceil_mode = false;
  bool count_include_pad = true;  // average pooling: padded places count in the divisor
  std::optional<std::int64_t> divisor_override;  // average pooling: divide every window by this instead
  // TensorFlow's "SAME": the output is ceil(input / stride), with as much padding as that takes, the odd one after.
  // Padded places never count in an average. Leave padding at 0 and ceil_mode off.
  bool same = false;
};

::pluss::Series max_pool2d(const ::pluss::Series& input, const PoolOptions& options = {});
::pluss::Series avg_pool2d(const ::pluss::Series& input, const PoolOptions& options = {});

enum class PoolKind { Average, Max };

// Pools to the given output size {height, width}, choosing the windows from it.
::pluss::Series adaptive_pool2d(const ::pluss::Series& input, std::array<std::int64_t, 2> size,
                                PoolKind kind = PoolKind::Average);

}  // namespace pluss::ai
