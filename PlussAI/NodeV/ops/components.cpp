// Connected components, on whichever device holds the mask. Every set pixel starts with its own position as its name;
// each round it takes the smallest name among its neighbours, then the name that pixel has, which carries a name along a
// whole stretch at once. When nothing changes, each component is named after its first pixel.

#include <pluss/ai/insight/ops.h>

#include <pluss/ai/pooling.h>
#include <pluss/exception.h>

#include "CodeM/core/Series.h"

namespace pluss::ai::insight::ops {
namespace {

using ::pluss::ScalarType;
using ::pluss::Series;

// Pooling works on floating point, which counts exactly up to here.
constexpr std::int64_t kMostPixels = std::int64_t{1} << 24;

// The smallest value in each pixel's window of rows x columns.
Series smallest(const Series& plane, std::int64_t rows, std::int64_t columns) {
  const ::pluss::ai::PoolOptions window{
      .kernel = {rows, columns}, .stride = {1, 1}, .padding = {rows / 2, columns / 2}};
  return ::pluss::ai::max_pool2d(plane * -1.0, window) * -1.0;
}

}  // namespace

Series connected_components(const Series& mask, bool diagonal) {
  PLUSS_CHECK(mask.defined() && mask.dim() == 2, "insight::ops::connected_components: expected a mask [height, width]");
  const std::int64_t height = mask.size(0), width = mask.size(1), pixels = height * width;
  PLUSS_CHECK(pixels < kMostPixels, "insight::ops::connected_components: more than 16 million pixels");
  const auto count = [&] {
    return ::pluss::series::arange(0, static_cast<double>(pixels), 1).to(ScalarType::Int64).to(mask.platform());
  };
  if (pixels == 0) return count().reshape({height, width});

  const Series set = mask.ne(0).contiguous().reshape({pixels});
  const Series own = count().to(ScalarType::Float32);
  const Series outside = own * 0.0 + static_cast<double>(pixels);  // larger than any pixel's name
  Series name = ::pluss::series::where(set, own, outside);
  for (;;) {
    const Series plane = name.reshape({1, 1, height, width});
    const Series near = (diagonal ? smallest(plane, 3, 3) : smallest(plane, 3, 1).minimum(smallest(plane, 1, 3)));
    Series next = ::pluss::series::where(set, near.reshape({pixels}), outside);
    const Series named = next.to(ScalarType::Int64).clamp_max(static_cast<double>(pixels - 1));
    next = ::pluss::series::where(set, next.minimum(next.index_select(0, named)), outside);
    const bool settled = next.eq(name).to(ScalarType::Float32).amin().item<float>() > 0.0f;
    name = next;
    if (settled) break;
  }
  // A component's name is its first pixel; counting those pixels in order numbers the components.
  const Series first = set.logical_and(name.eq(own));
  const Series number = first.to(ScalarType::Int64).cumsum(0);
  const Series at = name.to(ScalarType::Int64).clamp_max(static_cast<double>(pixels - 1));
  return (number.index_select(0, at) * set.to(ScalarType::Int64)).reshape({height, width});
}

}  // namespace pluss::ai::insight::ops
