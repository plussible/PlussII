#pragma once

// Random augmentations, following torchvision's random transforms. They follow pluss's seed: after pluss::rng_seed(7) a
// program draws the same sequence on every run. A seed of your own (not 0) fixes one call, so an image and its mask can
// be changed alike. One draw is applied to everything passed in: give images one at a time to vary them.

#include <pluss/ai/insight/transforms/geometry.h>
#include <pluss/core.h>

#include <array>
#include <cstdint>

namespace pluss::ai::insight {

struct CropRange {
  std::array<double, 2> scale{0.08, 1.0};              // the window's share of the image's area
  std::array<double, 2> ratio{3.0 / 4.0, 4.0 / 3.0};  // its width over its height
};

struct AffineRange {
  double degrees = 0.0;                     // turned by up to this either way
  std::array<double, 2> translate{0, 0};    // moved by up to these shares of the width and height
  std::array<double, 2> scale{1.0, 1.0};    // scaled by a factor from this range
  double shear = 0.0;                       // sheared along x by up to this many degrees either way
};

// Brightness, contrast and saturation are each scaled by a factor in [max(0, 1 - amount), 1 + amount], the hue turned
// by up to `hue` (at most 0.5) either way. An amount of 0 leaves that quality alone.
struct Jitter {
  double brightness = 0.0;
  double contrast = 0.0;
  double saturation = 0.0;
  double hue = 0.0;
};

namespace random {

// A window of {height, width} at a random place; the image must be at least that large.
::pluss::Series crop(const ::pluss::Series& image, std::array<std::int64_t, 2> size, std::uint64_t seed = 0);

// Mirrored with this probability.
::pluss::Series hflip(const ::pluss::Series& image, double probability = 0.5, std::uint64_t seed = 0);
::pluss::Series vflip(const ::pluss::Series& image, double probability = 0.5, std::uint64_t seed = 0);

// A window of random area and shape, resized to {height, width}.
::pluss::Series resized_crop(const ::pluss::Series& image, std::array<std::int64_t, 2> size, const CropRange& range = {},
                             ResizeOptions options = {}, std::uint64_t seed = 0);

// insight::rotate by an angle in -degrees..degrees.
::pluss::Series rotate(const ::pluss::Series& image, double degrees, const WarpOptions& options = {},
                       std::uint64_t seed = 0);

// insight::affine with every quantity drawn from the range.
::pluss::Series affine(const ::pluss::Series& image, const AffineRange& range, const WarpOptions& options = {},
                       std::uint64_t seed = 0);

// The transforms above that move pixels, for boxes: with the seed that moved a picture, its boxes move with it.
Boxes crop(const Boxes& boxes, std::array<std::int64_t, 2> size, std::uint64_t seed = 0);
Boxes hflip(const Boxes& boxes, double probability = 0.5, std::uint64_t seed = 0);
Boxes vflip(const Boxes& boxes, double probability = 0.5, std::uint64_t seed = 0);
Boxes resized_crop(const Boxes& boxes, std::array<std::int64_t, 2> size, const CropRange& range = {},
                   ResizeOptions options = {}, std::uint64_t seed = 0);
Boxes rotate(const Boxes& boxes, double degrees, const WarpOptions& options = {}, std::uint64_t seed = 0);
Boxes affine(const Boxes& boxes, const AffineRange& range, const WarpOptions& options = {}, std::uint64_t seed = 0);

// The four adjustments, with random factors, in a random order.
::pluss::Series color_jitter(const ::pluss::Series& image, const Jitter& jitter, std::uint64_t seed = 0);

}  // namespace random
}  // namespace pluss::ai::insight
