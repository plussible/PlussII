#pragma once

// Shared by the NodeV implementation files: what counts as an image, and the few shape helpers they all need.

#include <pluss/core.h>
#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pluss::ai::insight::detail {

inline std::vector<std::int64_t> shape_of(const ::pluss::Series& x) {
  const auto sizes = x.sizes();
  return std::vector<std::int64_t>(sizes.begin(), sizes.end());
}

// [..., channels, height, width], or [height, width] where `planes` is allowed.
inline void check_image(const ::pluss::Series& image, const char* op, bool planes = false) {
  PLUSS_CHECK(image.defined() && image.dim() >= (planes ? 2 : 3),
              std::string("insight::") + op + ": expected an image shaped [..., channels, height, width]");
}

inline std::int64_t channels_of(const ::pluss::Series& image) { return image.size(image.dim() - 3); }
inline std::int64_t height_of(const ::pluss::Series& image) { return image.size(image.dim() - 2); }
inline std::int64_t width_of(const ::pluss::Series& image) { return image.size(image.dim() - 1); }

inline ::pluss::Series blank(const std::vector<std::int64_t>& shape, ::pluss::ScalarType dtype) {
  return ::pluss::codem::factory::empty(shape, dtype);
}

}  // namespace pluss::ai::insight::detail
