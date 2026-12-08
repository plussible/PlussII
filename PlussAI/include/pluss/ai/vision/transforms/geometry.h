#pragma once

// Changing which pixels an image has: resizing, cropping, flipping, padding, rotating and other affine warps.

#include <pluss/ai/interpolate.h>
#include <pluss/ai/pad.h>
#include <pluss/core.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace pluss::ai::vision {

using ::pluss::ai::InterpolationMode;
using ::pluss::ai::pad;
using ::pluss::ai::PadMode;

struct ResizeOptions {
  InterpolationMode mode = InterpolationMode::Bilinear;
  bool antialias = true;  // ignored by the nearest modes
};

// Resizes to {height, width}.
::pluss::Series resize(const ::pluss::Series& image, std::array<std::int64_t, 2> size, ResizeOptions options = {});

// Resizes so that the shorter edge becomes `size`, keeping the aspect ratio. With max_size, the longer edge is held to
// at most that.
::pluss::Series resize(const ::pluss::Series& image, std::int64_t size, ResizeOptions options = {},
                       std::optional<std::int64_t> max_size = std::nullopt);

// The window of height x width whose top left corner is at (top, left). Parts outside the image are zero.
::pluss::Series crop(const ::pluss::Series& image, std::int64_t top, std::int64_t left, std::int64_t height,
                     std::int64_t width);

// The window of {height, width} at the centre of the image; zero around it if the image is smaller.
::pluss::Series center_crop(const ::pluss::Series& image, std::array<std::int64_t, 2> size);

// crop followed by resize.
::pluss::Series resized_crop(const ::pluss::Series& image, std::int64_t top, std::int64_t left, std::int64_t height,
                             std::int64_t width, std::array<std::int64_t, 2> size, ResizeOptions options = {});

// Mirrors the image left to right (hflip) or top to bottom (vflip).
::pluss::Series hflip(const ::pluss::Series& image);
::pluss::Series vflip(const ::pluss::Series& image);

struct WarpOptions {
  InterpolationMode mode = InterpolationMode::Nearest;  // Nearest or Bilinear
  bool expand = false;  // rotate: grow the output until it holds the whole turned image
  std::vector<double> fill{};  // what shows from outside the image: one value, or one per channel; empty is zero
  std::optional<std::array<double, 2>> center{};  // {x, y} in pixels from the top left; the middle if unset
};

// Turns the image counter-clockwise by `angle` degrees.
::pluss::Series rotate(const ::pluss::Series& image, double angle, const WarpOptions& options = {});

// Turns clockwise by `angle` degrees, shears by {x, y} degrees, scales, then moves by {x, y} pixels, as torchvision's
// affine does. The output has the input's size.
::pluss::Series affine(const ::pluss::Series& image, double angle, std::array<double, 2> translate, double scale,
                       std::array<double, 2> shear, const WarpOptions& options = {});

// Boxes of a picture, [N, 4] (x1, y1, x2, y2) in pixels, with the picture's size. Every transform above that moves
// pixels also takes boxes and moves them to match, as torchvision.transforms.v2 does: cut to the new picture, and after a
// rotation or affine warp the upright box around the moved corners. A box that left the picture ends up with no width or
// height (ops::keep_large finds the rest).
struct Boxes {
  ::pluss::Series xyxy;
  std::int64_t height = 0;
  std::int64_t width = 0;
};

Boxes resize(const Boxes& boxes, std::array<std::int64_t, 2> size, ResizeOptions options = {});
Boxes resize(const Boxes& boxes, std::int64_t size, ResizeOptions options = {},
             std::optional<std::int64_t> max_size = std::nullopt);
Boxes crop(const Boxes& boxes, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width);
Boxes center_crop(const Boxes& boxes, std::array<std::int64_t, 2> size);
Boxes resized_crop(const Boxes& boxes, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width,
                   std::array<std::int64_t, 2> size, ResizeOptions options = {});
Boxes hflip(const Boxes& boxes);
Boxes vflip(const Boxes& boxes);
Boxes rotate(const Boxes& boxes, double angle, const WarpOptions& options = {});
Boxes affine(const Boxes& boxes, double angle, std::array<double, 2> translate, double scale,
             std::array<double, 2> shear, const WarpOptions& options = {});

}  // namespace pluss::ai::vision
