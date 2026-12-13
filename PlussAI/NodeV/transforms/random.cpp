#include "pluss/detail/portable_random.h"
#include <pluss/ai/insight/transforms/random.h>

#include <pluss/ai/insight/transforms/color.h>

#include "../core/image.h"

#include "pluss/tils/kit/rng_seed.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace pluss::ai::insight::random {
namespace {

using ::pluss::Series;

// The draws of one call: from its own seed, or the next of pluss's.
std::mt19937_64 draws(std::uint64_t seed) { return std::mt19937_64(::pluss::tils::seed_or_next(seed)); }

double between(std::mt19937_64& generator, double low, double high) {
  return low == high ? low : low + (high - low) * ::pluss::detail::portable_unit(generator);
}

std::int64_t whole(std::mt19937_64& generator, std::int64_t low, std::int64_t high) {
  return low + static_cast<std::int64_t>(::pluss::detail::portable_below(generator, static_cast<std::uint64_t>(high - low) + 1));
}

bool happens(std::mt19937_64& generator, double probability, const char* op) {
  PLUSS_CHECK(probability >= 0.0 && probability <= 1.0, std::string("insight::random::") + op + ": not a probability");
  return std::bernoulli_distribution(probability)(generator);
}

// The size of what is being moved: a picture or its boxes. The draws depend on nothing else, so one seed moves both
// alike.
std::array<std::int64_t, 2> extent(const Series& image, const char* op) {
  detail::check_image(image, op, /*planes=*/true);
  return {detail::height_of(image), detail::width_of(image)};
}
std::array<std::int64_t, 2> extent(const Boxes& boxes, const char*) { return {boxes.height, boxes.width}; }

template <class Moved>
Moved crop_(const Moved& image, std::array<std::int64_t, 2> size, std::uint64_t seed) {
  auto generator = draws(seed);
  const auto [height, width] = extent(image, "random::crop");
  PLUSS_CHECK(size[0] > 0 && size[1] > 0 && size[0] <= height && size[1] <= width,
              "insight::random::crop: the window must be positive and fit in the image");
  const std::int64_t top = whole(generator, 0, height - size[0]);
  const std::int64_t left = whole(generator, 0, width - size[1]);
  return ::pluss::ai::insight::crop(image, top, left, size[0], size[1]);
}

template <class Moved>
Moved hflip_(const Moved& image, double probability, std::uint64_t seed) {
  auto generator = draws(seed);
  return happens(generator, probability, "hflip") ? ::pluss::ai::insight::hflip(image) : image;
}

template <class Moved>
Moved vflip_(const Moved& image, double probability, std::uint64_t seed) {
  auto generator = draws(seed);
  return happens(generator, probability, "vflip") ? ::pluss::ai::insight::vflip(image) : image;
}

template <class Moved>
Moved resized_crop_(const Moved& image, std::array<std::int64_t, 2> size, const CropRange& range, ResizeOptions options,
                    std::uint64_t seed) {
  auto generator = draws(seed);
  PLUSS_CHECK(range.scale[0] > 0 && range.scale[0] <= range.scale[1] && range.ratio[0] > 0 &&
                  range.ratio[0] <= range.ratio[1],
              "insight::random::resized_crop: scale and ratio are positive ranges");
  const auto [height, width] = extent(image, "random::resized_crop");
  const double area = static_cast<double>(height * width);
  constexpr int kTries = 10;  // before it falls back to the centre
  for (int attempt = 0; attempt < kTries; ++attempt) {
    const double target = area * between(generator, range.scale[0], range.scale[1]);
    const double ratio = std::exp(between(generator, std::log(range.ratio[0]), std::log(range.ratio[1])));
    const auto w = static_cast<std::int64_t>(std::nearbyint(std::sqrt(target * ratio)));
    const auto h = static_cast<std::int64_t>(std::nearbyint(std::sqrt(target / ratio)));
    if (w > 0 && w <= width && h > 0 && h <= height) {
      const std::int64_t top = whole(generator, 0, height - h);
      const std::int64_t left = whole(generator, 0, width - w);
      return ::pluss::ai::insight::resized_crop(image, top, left, h, w, size, options);
    }
  }
  // The largest central window whose shape lies in the range.
  std::int64_t w = width, h = height;
  const double shape = static_cast<double>(width) / static_cast<double>(height);
  if (shape < range.ratio[0]) {
    h = static_cast<std::int64_t>(std::nearbyint(static_cast<double>(w) / range.ratio[0]));
  } else if (shape > range.ratio[1]) {
    w = static_cast<std::int64_t>(std::nearbyint(static_cast<double>(h) * range.ratio[1]));
  }
  return ::pluss::ai::insight::resized_crop(image, (height - h) / 2, (width - w) / 2, h, w, size, options);
}

template <class Moved>
Moved rotate_(const Moved& image, double degrees, const WarpOptions& options, std::uint64_t seed) {
  auto generator = draws(seed);
  PLUSS_CHECK(degrees >= 0.0, "insight::random::rotate: degrees must not be negative");
  return ::pluss::ai::insight::rotate(image, between(generator, -degrees, degrees), options);
}

template <class Moved>
Moved affine_(const Moved& image, const AffineRange& range, const WarpOptions& options, std::uint64_t seed) {
  auto generator = draws(seed);
  PLUSS_CHECK(range.degrees >= 0 && range.shear >= 0 && range.translate[0] >= 0 && range.translate[1] >= 0 &&
                  range.scale[0] > 0 && range.scale[0] <= range.scale[1],
              "insight::random::affine: amounts must not be negative, and scale is a positive range");
  const double angle = between(generator, -range.degrees, range.degrees);
  const auto [height, width] = extent(image, "random::affine");
  const double across = range.translate[0] * static_cast<double>(width);
  const double down = range.translate[1] * static_cast<double>(height);
  const std::array<double, 2> move{std::nearbyint(between(generator, -across, across)),
                                   std::nearbyint(between(generator, -down, down))};
  const double scale = between(generator, range.scale[0], range.scale[1]);
  const double shear = between(generator, -range.shear, range.shear);
  return ::pluss::ai::insight::affine(image, angle, move, scale, {shear, 0.0}, options);
}

}  // namespace

Series crop(const Series& image, std::array<std::int64_t, 2> size, std::uint64_t seed) {
  return crop_(image, size, seed);
}
Boxes crop(const Boxes& boxes, std::array<std::int64_t, 2> size, std::uint64_t seed) { return crop_(boxes, size, seed); }
Series hflip(const Series& image, double probability, std::uint64_t seed) { return hflip_(image, probability, seed); }
Boxes hflip(const Boxes& boxes, double probability, std::uint64_t seed) { return hflip_(boxes, probability, seed); }
Series vflip(const Series& image, double probability, std::uint64_t seed) { return vflip_(image, probability, seed); }
Boxes vflip(const Boxes& boxes, double probability, std::uint64_t seed) { return vflip_(boxes, probability, seed); }
Series resized_crop(const Series& image, std::array<std::int64_t, 2> size, const CropRange& range, ResizeOptions options,
                    std::uint64_t seed) {
  return resized_crop_(image, size, range, options, seed);
}
Boxes resized_crop(const Boxes& boxes, std::array<std::int64_t, 2> size, const CropRange& range, ResizeOptions options,
                   std::uint64_t seed) {
  return resized_crop_(boxes, size, range, options, seed);
}
Series rotate(const Series& image, double degrees, const WarpOptions& options, std::uint64_t seed) {
  return rotate_(image, degrees, options, seed);
}
Boxes rotate(const Boxes& boxes, double degrees, const WarpOptions& options, std::uint64_t seed) {
  return rotate_(boxes, degrees, options, seed);
}
Series affine(const Series& image, const AffineRange& range, const WarpOptions& options, std::uint64_t seed) {
  return affine_(image, range, options, seed);
}
Boxes affine(const Boxes& boxes, const AffineRange& range, const WarpOptions& options, std::uint64_t seed) {
  return affine_(boxes, range, options, seed);
}

Series color_jitter(const Series& image, const Jitter& jitter, std::uint64_t seed) {
  auto generator = draws(seed);
  PLUSS_CHECK(jitter.brightness >= 0 && jitter.contrast >= 0 && jitter.saturation >= 0 && jitter.hue >= 0 &&
                  jitter.hue <= 0.5,
              "insight::random::color_jitter: amounts must not be negative, and hue at most 0.5");
  const auto factor = [&](double amount) { return between(generator, std::max(0.0, 1.0 - amount), 1.0 + amount); };
  std::array<int, 4> order{0, 1, 2, 3};
  ::pluss::detail::portable_shuffle(order.begin(), order.end(), generator);
  Series out = image;
  for (const int which : order) {
    if (which == 0 && jitter.brightness > 0) out = adjust_brightness(out, factor(jitter.brightness));
    if (which == 1 && jitter.contrast > 0) out = adjust_contrast(out, factor(jitter.contrast));
    if (which == 2 && jitter.saturation > 0) out = adjust_saturation(out, factor(jitter.saturation));
    if (which == 3 && jitter.hue > 0) out = adjust_hue(out, between(generator, -jitter.hue, jitter.hue));
  }
  return out;
}

}  // namespace pluss::ai::insight::random
