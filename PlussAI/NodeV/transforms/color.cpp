// Adopted in part from torchvision.
#include <pluss/ai/insight/transforms/color.h>
#include <pluss/ai/insight/transforms/convert.h>

#include "../core/image.h"

#include "MSharp/Parallel.h"

#include <array>

namespace pluss::ai::insight {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

constexpr float kRed = 0.2989f;
constexpr float kGreen = 0.587f;
constexpr float kBlue = 0.114f;
constexpr std::int64_t kPixelsPerBlock = 1 << 14;  // below this a block is not worth another thread

// Integer pixels: the weighted sum in float, truncated back to the pixel type.
template <class T>
Series integer_luma(const Series& image) {
  const Series source = image.contiguous();
  std::vector<std::int64_t> shape = detail::shape_of(image);
  const std::int64_t pixels = shape[shape.size() - 2] * shape[shape.size() - 1];
  shape[shape.size() - 3] = 1;
  Series out = detail::blank(shape, image.scalar_type());
  const T* x = reinterpret_cast<const T*>(source.raw_data());
  T* y = reinterpret_cast<T*>(out.raw_data());
  msharp::parallel_for(0, out.numel(), kPixelsPerBlock, [&](std::int64_t from, std::int64_t to) {
    for (std::int64_t i = from; i < to; ++i) {
      const T* red = x + (i / pixels) * 3 * pixels + i % pixels;
      const float luma = static_cast<float>(red[0]) * kRed + static_cast<float>(red[pixels]) * kGreen +
                         static_cast<float>(red[2 * pixels]) * kBlue;
      y[i] = static_cast<T>(luma);
    }
  });
  return out;
}

// The largest value of an image of this dtype.
double limit_of(ScalarType dtype) {
  if (dtype == ScalarType::UInt8) return 255.0;
  return dtype == ScalarType::UInt16 ? 65535.0 : 1.0;
}

bool floating(ScalarType dtype) { return dtype == ScalarType::Float32 || dtype == ScalarType::Float64; }

// Where pixel arithmetic is done.
ScalarType working(const Series& image) { return floating(image.scalar_type()) ? image.scalar_type() : ScalarType::Float32; }

std::int64_t check_colour(const Series& image, const char* op) {
  detail::check_image(image, op);
  const std::int64_t channels = detail::channels_of(image);
  PLUSS_CHECK(channels == 1 || channels == 3, std::string("insight::") + op + ": expected 1 or 3 channels");
  const ScalarType dtype = image.scalar_type();
  PLUSS_CHECK(floating(dtype) || dtype == ScalarType::UInt8 || dtype == ScalarType::UInt16,
              std::string("insight::") + op + ": supported dtypes are UInt8, UInt16, Float32 and Float64");
  return channels;
}

// Held to the image's range and given back in its dtype.
Series in_range(const Series& values, ScalarType dtype) {
  const Series held = values.clamp(0.0, limit_of(dtype));
  return floating(dtype) ? held : held.to(dtype);
}

Series blend(const Series& image, const Series& other, double ratio) {
  return in_range(image.to(working(image)).mul(ratio).add(other.mul(1.0 - ratio)), image.scalar_type());
}

}  // namespace

Series adjust_brightness(const Series& image, double factor) {
  check_colour(image, "adjust_brightness");
  PLUSS_CHECK(factor >= 0.0, "insight::adjust_brightness: the factor must not be negative");
  return in_range(image.to(working(image)).mul(factor), image.scalar_type());
}

Series adjust_contrast(const Series& image, double factor) {
  const std::int64_t channels = check_colour(image, "adjust_contrast");
  PLUSS_CHECK(factor >= 0.0, "insight::adjust_contrast: the factor must not be negative");
  const Series grey = (channels == 3 ? grayscale(image) : image).to(working(image));
  const std::int64_t first = image.dim() - 3;
  const Series mean = grey.mean(std::vector<std::int64_t>{first, first + 1, first + 2}, true);
  return blend(image, mean, factor);
}

Series adjust_saturation(const Series& image, double factor) {
  const std::int64_t channels = check_colour(image, "adjust_saturation");
  PLUSS_CHECK(factor >= 0.0, "insight::adjust_saturation: the factor must not be negative");
  if (channels == 1) return image;
  return blend(image, grayscale(image).to(working(image)), factor);
}

// To hue, saturation and value, the hue turned, and back.
Series adjust_hue(const Series& image, double shift) {
  const std::int64_t channels = check_colour(image, "adjust_hue");
  PLUSS_CHECK(shift >= -0.5 && shift <= 0.5, "insight::adjust_hue: the shift must lie in -0.5..0.5");
  if (channels == 1 || image.numel() == 0) return image;
  const std::int64_t dim = image.dim() - 3;
  const ScalarType dtype = working(image);
  const Series x = to_dtype(image, dtype, true);
  const Series r = x.slice(dim, 0, 1), g = x.slice(dim, 1, 2), b = x.slice(dim, 2, 3);
  const Series high = r.maximum(g).maximum(b);
  const Series low = r.minimum(g).minimum(b);
  const Series one = ::pluss::series::ones_like(high);
  const Series grey = high.eq(low);
  const Series range = high.sub(low);
  const Series saturation = range.div(::pluss::series::where(grey, one, high));
  const Series divisor = ::pluss::series::where(grey, one, range);
  const Series rc = high.sub(r).div(divisor), gc = high.sub(g).div(divisor), bc = high.sub(b).div(divisor);

  const Series red_high = high.eq(r).to(dtype);
  const Series red_low = one.sub(red_high);
  const Series green_high = high.eq(g).to(dtype);
  Series hue = bc.sub(gc).mul(red_high)
                   .add(rc.add(2.0).sub(bc).mul(green_high.mul(red_low)))
                   .add(gc.add(4.0).sub(rc).mul(red_low.mul(one.sub(green_high))));
  hue = hue.mul(1.0 / 6.0).add(1.0).remainder(1.0).add(shift).remainder(1.0);

  const Series sector_value = hue.mul(6.0);
  const Series whole = sector_value.floor();
  const Series part = sector_value.sub(whole);
  const Series sector = whole.remainder(6.0);
  const Series v = high;
  const Series p = one.sub(saturation).mul(v).clamp(0.0, 1.0);
  const Series q = one.sub(saturation.mul(part)).mul(v).clamp(0.0, 1.0);
  const Series t = saturation.mul(part).add(one.sub(saturation)).mul(v).clamp(0.0, 1.0);
  // One of six values for each of the six sectors of the colour circle.
  const auto pick = [&](const std::array<Series, 6>& by_sector) {
    Series out = by_sector[5];
    for (int i = 4; i >= 0; --i) out = ::pluss::series::where(sector.eq(static_cast<double>(i)), by_sector[i], out);
    return out;
  };
  const Series red = pick({v, q, p, p, t, v});
  const Series green = pick({t, v, v, q, p, p});
  const Series blue = pick({p, p, t, v, v, q});
  return to_dtype(red.unite({green, blue}, dim), image.scalar_type(), true);
}

Series grayscale(const Series& image, std::int64_t channels) {
  detail::check_image(image, "grayscale");
  PLUSS_CHECK(channels == 1 || channels == 3, "insight::grayscale: channels must be 1 or 3");
  const std::int64_t dim = image.dim() - 3;
  const std::int64_t have = detail::channels_of(image);
  PLUSS_CHECK(have == 1 || have == 3, "insight::grayscale: expected an image with 1 or 3 channels");
  const ScalarType dtype = image.scalar_type();
  const bool bytes = dtype == ScalarType::UInt8 || dtype == ScalarType::UInt16;
  PLUSS_CHECK(bytes || dtype == ScalarType::Float32 || dtype == ScalarType::Float64,
              "insight::grayscale: supported dtypes are UInt8, UInt16, Float32 and Float64");
  const auto weighted = [&](const Series& x) {
    return x.slice(dim, 0, 1) * kRed + x.slice(dim, 1, 2) * kGreen + x.slice(dim, 2, 3) * kBlue;
  };

  Series luma;
  if (have == 1) {
    luma = image.clone();
  } else if (!bytes) {
    luma = weighted(image);
  } else if (!image.is_cpu()) {
    luma = weighted(image.to(ScalarType::Float32)).to(dtype);
  } else if (dtype == ScalarType::UInt8) {
    luma = integer_luma<std::uint8_t>(image);
  } else {
    luma = integer_luma<std::uint16_t>(image);
  }
  if (channels == 1) return luma;
  return luma.unite({luma, luma}, dim);
}

}  // namespace pluss::ai::insight
