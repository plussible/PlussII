#include <pluss/ai/insight/transforms/convert.h>

#include "../core/image.h"

#include "MSharp/Parallel.h"

#include <algorithm>
#include <limits>
#include <type_traits>

namespace pluss::ai::insight {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

constexpr std::int64_t kValuesPerBlock = 1 << 15;  // below this a block is not worth another thread

template <class T>
constexpr bool is_integer = std::is_integral_v<T>;

// One value from type S to type D. Integer types hold 0..max; float types hold 0..1 when scaled.
template <class S, class D>
D converted(S value, bool scale) {
  if constexpr (std::is_same_v<S, D>) {
    return value;
  } else if constexpr (!is_integer<S> && is_integer<D>) {
    if (!scale) return static_cast<D>(static_cast<std::int64_t>(value));
    // The largest value plus a margin below one, so that 1.0 maps to the top of the range and the rest truncates.
    // Float32 cannot hold that margin above 65535, so the product is held to the range: 1.0 must not wrap to 0.
    const S top = static_cast<S>(std::numeric_limits<D>::max());
    const S factor = static_cast<S>(static_cast<double>(std::numeric_limits<D>::max()) + 1.0 - 1e-3);
    return static_cast<D>(static_cast<std::int64_t>(std::clamp(value * factor, S(0), top)));
  } else if constexpr (is_integer<S> && !is_integer<D>) {
    const D factor = scale ? static_cast<D>(1.0 / static_cast<double>(std::numeric_limits<S>::max())) : D(1);
    return static_cast<D>(value) * factor;
  } else if constexpr (is_integer<S> && is_integer<D>) {
    constexpr int shift = static_cast<int>(sizeof(S) > sizeof(D) ? sizeof(S) - sizeof(D) : sizeof(D) - sizeof(S)) * 8;
    if (!scale) return static_cast<D>(value);
    if constexpr (sizeof(S) > sizeof(D)) return static_cast<D>(value >> shift);
    else return static_cast<D>(static_cast<D>(value) << shift);
  } else {
    return static_cast<D>(value);
  }
}

template <class S, class D>
Series convert_values(const Series& image, ScalarType dtype, bool scale) {
  const Series source = image.contiguous();
  Series out = detail::blank(detail::shape_of(image), dtype);
  const S* x = reinterpret_cast<const S*>(source.raw_data());
  D* y = reinterpret_cast<D*>(out.raw_data());
  msharp::parallel_for(0, source.numel(), kValuesPerBlock, [&](std::int64_t from, std::int64_t to) {
    for (std::int64_t i = from; i < to; ++i) y[i] = converted<S, D>(x[i], scale);
  });
  return out;
}

template <class S>
Series convert_from(const Series& image, ScalarType dtype, bool scale) {
  switch (dtype) {
    case ScalarType::UInt8: return convert_values<S, std::uint8_t>(image, dtype, scale);
    case ScalarType::UInt16: return convert_values<S, std::uint16_t>(image, dtype, scale);
    case ScalarType::Float32: return convert_values<S, float>(image, dtype, scale);
    case ScalarType::Float64: return convert_values<S, double>(image, dtype, scale);
    default: PLUSS_FAIL("insight::to_dtype: supported dtypes are UInt8, UInt16, Float32 and Float64");
  }
}

bool is_float(ScalarType dtype) { return dtype == ScalarType::Float32 || dtype == ScalarType::Float64; }

double top_of(ScalarType dtype) {
  if (dtype == ScalarType::UInt8) return std::numeric_limits<std::uint8_t>::max();
  PLUSS_CHECK(dtype == ScalarType::UInt16, "insight::to_dtype: supported dtypes are UInt8, UInt16, Float32 and Float64");
  return std::numeric_limits<std::uint16_t>::max();
}

// The same conversion written with Series operations, so that an image on a GPU stays there.
Series convert_on_device(const Series& image, ScalarType dtype, bool scale) {
  const ScalarType from = image.scalar_type();
  if (is_float(from)) {
    PLUSS_CHECK(!is_float(dtype), "insight::to_dtype: float to float is a cast");
    return (scale ? (image * (top_of(dtype) + 1.0 - 1e-3)).clamp(0.0, top_of(dtype)) : image).to(dtype);
  }
  if (is_float(dtype)) {
    const Series values = image.to(dtype);
    return scale ? values * (1.0 / top_of(from)) : values;
  }
  // Between the integer types, through Float32, which holds every 16-bit value and the shifts between them exactly.
  const Series values = image.to(ScalarType::Float32);
  if (!scale) return values.to(dtype);
  return (values * ((top_of(dtype) + 1.0) / (top_of(from) + 1.0))).to(dtype);
}

}  // namespace

Series to_dtype(const Series& image, ScalarType dtype, bool scale) {
  PLUSS_CHECK(image.defined(), "insight::to_dtype: undefined image");
  if (image.scalar_type() == dtype) return image;
  // Between float types the value range is the same, and the cast has to stay differentiable.
  if (is_float(image.scalar_type()) && is_float(dtype)) return image.to(dtype);
  if (!image.is_cpu()) return convert_on_device(image, dtype, scale);
  switch (image.scalar_type()) {
    case ScalarType::UInt8: return convert_from<std::uint8_t>(image, dtype, scale);
    case ScalarType::UInt16: return convert_from<std::uint16_t>(image, dtype, scale);
    case ScalarType::Float32: return convert_from<float>(image, dtype, scale);
    case ScalarType::Float64: return convert_from<double>(image, dtype, scale);
    default: PLUSS_FAIL("insight::to_dtype: supported dtypes are UInt8, UInt16, Float32 and Float64");
  }
}

Series normalize(const Series& image, ::pluss::RangeView<double> mean, ::pluss::RangeView<double> std) {
  detail::check_image(image, "normalize");
  PLUSS_CHECK(is_float(image.scalar_type()), "insight::normalize: expected a float image; convert it with to_dtype first");
  const std::int64_t channels = detail::channels_of(image);
  const auto per_channel = [&](::pluss::RangeView<double> given, const char* what) {
    const std::int64_t n = static_cast<std::int64_t>(given.size());
    PLUSS_CHECK(n == 1 || n == channels, std::string("insight::normalize: ") + what + " needs one value or one per channel");
    Series values = detail::blank({n, 1, 1}, ScalarType::Float64);
    double* to = reinterpret_cast<double*>(values.raw_data());
    for (std::int64_t i = 0; i < n; ++i) to[i] = given[static_cast<std::size_t>(i)];
    return values.to(image.platform(), image.scalar_type());
  };
  for (const double s : std) {
    const bool zero = image.scalar_type() == ScalarType::Float32 ? static_cast<float>(s) == 0.0f : s == 0.0;
    PLUSS_CHECK(!zero, "insight::normalize: std holds a zero in the image's dtype");
  }
  return (image - per_channel(mean, "mean")) / per_channel(std, "std");
}

}  // namespace pluss::ai::insight
