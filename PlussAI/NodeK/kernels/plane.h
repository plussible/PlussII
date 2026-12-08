#pragma once

// Shared by the kernels that work on the last two dimensions of a Series.

#include "CodeM/core/Series.h"
#include "CodeM/core/SeriesTape.h"
#include "MSharp/Parallel.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace pluss::ai::detail::plane {

using ::pluss::Series;
using ::pluss::codem::ScalarType;
namespace tape = ::pluss::codem::series_tape;

constexpr std::int64_t kElementsPerBlock = 1 << 15;  // multiply-adds below which a block is not worth another thread
inline std::int64_t grain_of(std::int64_t work_per_item) {
  return std::max<std::int64_t>(1, kElementsPerBlock / std::max<std::int64_t>(1, work_per_item));
}

inline std::vector<std::int64_t> shape_of(const Series& x) {
  const auto sizes = x.sizes();
  return std::vector<std::int64_t>(sizes.begin(), sizes.end());
}

inline Series blank(const std::vector<std::int64_t>& shape, ScalarType dtype,
                    ::pluss::Platform platform = ::pluss::Platform::CPU) {
  return ::pluss::codem::factory::empty(shape, dtype, platform);
}

}  // namespace pluss::ai::detail::plane
