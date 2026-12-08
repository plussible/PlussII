// pluss::ai::interpolate: a pass along the width, then one along the height. The passes run on whichever backend holds
// the data.

#include <pluss/ai/interpolate.h>

#include <pluss/exception.h>

#include "axis_pass.h"
#include "plane.h"

#include <memory>

namespace pluss::ai {
namespace {

using namespace detail::plane;

bool is_nearest(InterpolationMode mode) {
  return mode == InterpolationMode::Nearest || mode == InterpolationMode::NearestExact;
}

template <class T>
Series resample_float(const Series& input, std::array<std::int64_t, 2> size, const InterpolateOptions& options) {
  const std::int64_t height_in = input.size(2);
  const std::int64_t width_in = input.size(3);
  const std::int64_t height = size[0];
  const std::int64_t width = size[1];
  if (height == height_in && width == width_in) return input.clone();

  std::shared_ptr<const Taps<T>> across;
  std::shared_ptr<const Taps<T>> down;
  if (width != width_in) across = std::make_shared<const Taps<T>>(make_taps<T>(width_in, width, options));
  if (height != height_in) down = std::make_shared<const Taps<T>>(make_taps<T>(height_in, height, options));
  return weigh_plane(input, std::move(across), std::move(down), "interpolate");
}

Series resample_bytes(const Series& input, std::array<std::int64_t, 2> size, const InterpolateOptions& options) {
  const std::vector<std::int64_t> shape = shape_of(input);
  const std::int64_t planes = shape[0] * shape[1];
  const std::int64_t height_in = shape[2];
  const std::int64_t width_in = shape[3];
  const std::int64_t height = size[0];
  const std::int64_t width = size[1];
  if (height == height_in && width == width_in) return input.clone();
  const bool nearest = is_nearest(options.mode);
  const bool cubic = options.mode == InterpolationMode::Bicubic;
  const std::byte unused{0};

  const auto pass = [&](const Series& source, Series& target, Axis axis, std::int64_t out) {
    if (nearest) {
      copy_axis(source, target, axis, make_taps<float>(axis.in, out, options), &unused);
      return;
    }
    weigh_axis(source, target, axis,
               to_fixed(options.antialias ? antialias_taps<double>(axis.in, out, cubic, options.align_corners)
                                          : edge_gathered_taps(axis.in, out, cubic, options.align_corners)));
  };

  Series output = input.contiguous();
  if (width != width_in) {
    Series next = blank({shape[0], shape[1], height_in, width}, ScalarType::UInt8, input.platform());
    pass(output, next, {planes * height_in, width_in, 1}, width);
    output = next;
  }
  if (height != height_in) {
    Series next = blank({shape[0], shape[1], height, width}, ScalarType::UInt8, input.platform());
    pass(output, next, {planes, height_in, width}, height);
    output = next;
  }
  return output;
}

}  // namespace

Series interpolate(const Series& input, std::array<std::int64_t, 2> size, InterpolateOptions options) {
  PLUSS_CHECK(input.defined() && input.dim() == 4, "pluss::ai::interpolate: expected input with shape [N,C,H,W]");
  PLUSS_CHECK(size[0] > 0 && size[1] > 0, "pluss::ai::interpolate: the output size must be positive");
  PLUSS_CHECK(input.size(2) > 0 && input.size(3) > 0, "pluss::ai::interpolate: the input has no pixels");
  PLUSS_CHECK(!is_nearest(options.mode) || (!options.align_corners && !options.antialias),
              "pluss::ai::interpolate: align_corners and antialias apply to bilinear and bicubic only");
  switch (input.scalar_type()) {
    case ScalarType::Float32: return resample_float<float>(input, size, options);
    case ScalarType::Float64: return resample_float<double>(input, size, options);
    case ScalarType::UInt8: return resample_bytes(input, size, options);
    default: PLUSS_FAIL("pluss::ai::interpolate: expected Float32, Float64 or UInt8 values");
  }
}

}  // namespace pluss::ai
