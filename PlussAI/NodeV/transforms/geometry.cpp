// Adopted in part from torchvision.
#include <pluss/ai/insight/transforms/geometry.h>
#include <pluss/ai/grid.h>
#include <pluss/ai/insight/transforms/convert.h>

#include "../core/image.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pluss::ai::insight {

using ::pluss::Series;
using ::pluss::ScalarType;

Series resize(const Series& image, std::array<std::int64_t, 2> size, ResizeOptions options) {
  detail::check_image(image, "resize");
  PLUSS_CHECK(size[0] > 0 && size[1] > 0, "insight::resize: the output size must be positive");
  const std::int64_t height = detail::height_of(image);
  const std::int64_t width = detail::width_of(image);
  if (height == size[0] && width == size[1]) return image;

  const bool nearest =
      options.mode == InterpolationMode::Nearest || options.mode == InterpolationMode::NearestExact;
  InterpolateOptions how;
  how.mode = options.mode;
  how.antialias = !nearest && options.antialias;

  std::vector<std::int64_t> shape = detail::shape_of(image);
  std::int64_t images = 1;
  for (std::size_t d = 0; d + 3 < shape.size(); ++d) images *= shape[d];
  const std::int64_t channels = shape[shape.size() - 3];
  Series batch = image.contiguous().reshape({images, channels, height, width});

  // UInt8 images are resized with a bilinear filter through float and rounded; the bicubic
  // and nearest paths work on the bytes themselves.
  const bool through_float = image.scalar_type() == ScalarType::UInt8 && options.mode == InterpolationMode::Bilinear;
  if (through_float) batch = batch.to(ScalarType::Float32);
  Series out = interpolate(batch, size, how);
  if (through_float) out = to_dtype(out.round(), ScalarType::UInt8);

  shape[shape.size() - 2] = size[0];
  shape[shape.size() - 1] = size[1];
  return out.reshape(shape);
}

namespace {

// The {height, width} that gives the shorter edge `size`, with the longer one held to max_size.
std::array<std::int64_t, 2> edge_size(std::int64_t height, std::int64_t width, std::int64_t size,
                                      std::optional<std::int64_t> max_size) {
  PLUSS_CHECK(size > 0, "insight::resize: the output size must be positive");
  const std::int64_t shorter = std::min(height, width);
  const std::int64_t longer = std::max(height, width);
  std::int64_t new_shorter = size;
  std::int64_t new_longer = static_cast<std::int64_t>(static_cast<double>(size * longer) / static_cast<double>(shorter));
  if (max_size) {
    PLUSS_CHECK(*max_size > size, "insight::resize: max_size must be greater than the size of the shorter edge");
    if (new_longer > *max_size) {
      new_shorter = static_cast<std::int64_t>(static_cast<double>(*max_size * new_shorter) / static_cast<double>(new_longer));
      new_longer = *max_size;
    }
  }
  return width <= height ? std::array<std::int64_t, 2>{new_longer, new_shorter}
                         : std::array<std::int64_t, 2>{new_shorter, new_longer};
}

// The top left corner of the centred window of {height, width}. Where the picture is smaller than the window it sits in
// the middle, the odd pixel of border going after it; where it is larger the corner is rounded to even, as Python's
// round does.
std::array<std::int64_t, 2> centred_corner(std::int64_t height, std::int64_t width, std::array<std::int64_t, 2> size) {
  const auto corner = [](std::int64_t have, std::int64_t want) {
    if (want > have) return -((want - have) / 2);
    return static_cast<std::int64_t>(std::nearbyint(static_cast<double>(have - want) / 2.0));
  };
  return {corner(height, size[0]), corner(width, size[1])};
}

}  // namespace

Series resize(const Series& image, std::int64_t size, ResizeOptions options, std::optional<std::int64_t> max_size) {
  detail::check_image(image, "resize");
  return resize(image, edge_size(detail::height_of(image), detail::width_of(image), size, max_size), options);
}

Series crop(const Series& image, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width) {
  detail::check_image(image, "crop", /*planes=*/true);
  PLUSS_CHECK(height > 0 && width > 0, "insight::crop: the window must be positive");
  // A crop is a padding by negative amounts, which also supplies the zeros where the window leaves the image.
  const std::int64_t rows = detail::height_of(image);
  const std::int64_t columns = detail::width_of(image);
  return pad(image, {-left, left + width - columns, -top, top + height - rows});
}

Series center_crop(const Series& image, std::array<std::int64_t, 2> size) {
  detail::check_image(image, "center_crop", /*planes=*/true);
  const auto [top, left] = centred_corner(detail::height_of(image), detail::width_of(image), size);
  return crop(image, top, left, size[0], size[1]);
}

Series resized_crop(const Series& image, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width,
                    std::array<std::int64_t, 2> size, ResizeOptions options) {
  return resize(crop(image, top, left, height, width), size, options);
}

Series hflip(const Series& image) {
  detail::check_image(image, "hflip", /*planes=*/true);
  return image.flip(image.dim() - 1);
}

Series vflip(const Series& image) {
  detail::check_image(image, "vflip", /*planes=*/true);
  return image.flip(image.dim() - 2);
}

namespace {

// The inverse affine matrix: for each output pixel, measured from the centre, where it comes from.
std::array<double, 6> inverse_matrix(std::array<double, 2> center, double angle, std::array<double, 2> translate,
                                     double scale, std::array<double, 2> shear) {
  const double radians = std::numbers::pi / 180.0;
  const double rot = angle * radians, sx = shear[0] * radians, sy = shear[1] * radians;
  const double a = std::cos(rot - sy) / std::cos(sy);
  const double b = -std::cos(rot - sy) * std::tan(sx) / std::cos(sy) - std::sin(rot);
  const double c = std::sin(rot - sy) / std::cos(sy);
  const double d = -std::sin(rot - sy) * std::tan(sx) / std::cos(sy) + std::cos(rot);
  std::array<double, 6> m{d / scale, -b / scale, 0.0, -c / scale, a / scale, 0.0};
  m[2] += m[0] * (-center[0] - translate[0]) + m[1] * (-center[1] - translate[1]) + center[0];
  m[5] += m[3] * (-center[0] - translate[0]) + m[4] * (-center[1] - translate[1]) + center[1];
  return m;
}

// The matrix is measured from the image's middle.
std::array<double, 2> from_middle(std::int64_t height, std::int64_t width,
                                  const std::optional<std::array<double, 2>>& center) {
  if (!center) return {0.0, 0.0};
  return {(*center)[0] - 0.5 * static_cast<double>(width), (*center)[1] - 0.5 * static_cast<double>(height)};
}

void check_warp(const Series& image, const WarpOptions& options, const char* op) {
  detail::check_image(image, op);
  PLUSS_CHECK(options.mode == InterpolationMode::Nearest || options.mode == InterpolationMode::Bilinear,
              std::string("insight::") + op + ": the mode is Nearest or Bilinear");
  PLUSS_CHECK(options.fill.size() <= 1 || static_cast<std::int64_t>(options.fill.size()) == detail::channels_of(image),
              std::string("insight::") + op + ": fill is one value, or one per channel");
}

// The image read through `matrix` into an output of rows x columns.
Series warp(const Series& image, const std::array<double, 6>& matrix, std::int64_t rows, std::int64_t columns,
            const WarpOptions& options) {
  std::vector<std::int64_t> shape = detail::shape_of(image);
  const std::int64_t height = detail::height_of(image), width = detail::width_of(image);
  const std::int64_t channels = detail::channels_of(image);
  std::int64_t images = 1;
  for (std::size_t d = 0; d + 3 < shape.size(); ++d) images *= shape[d];
  shape[shape.size() - 2] = rows;
  shape[shape.size() - 1] = columns;

  const bool floating = ::pluss::codem::dtype_of(image.scalar_type()).is_floating();
  const ScalarType dtype = floating ? image.scalar_type() : ScalarType::Float32;
  const ::pluss::Config config = ::pluss::Config{}.with_dtype(dtype).with_platform(image.platform());
  Series values = image.contiguous().reshape({images, channels, height, width}).to(dtype);

  // Output pixel centres measured from the middle, mapped into the input's -1..1 by one matrix product.
  const auto line = [&](std::int64_t count) {
    return ::pluss::series::linspace(0.5 * (1.0 - static_cast<double>(count)),
                                     0.5 * (static_cast<double>(count) - 1.0), count, config);
  };
  const Series places = line(columns).reshape({1, columns, 1}).expand({rows, columns, 1})
                            .unite({line(rows).reshape({rows, 1, 1}).expand({rows, columns, 1}),
                                    ::pluss::series::ones({rows, columns, 1}, config)}, 2)
                            .reshape({rows * columns, 3});
  const double across = 0.5 * static_cast<double>(width), down = 0.5 * static_cast<double>(height);
  const Series theta = ::pluss::make_series(std::vector<double>{matrix[0] / across, matrix[3] / down,
                                                                matrix[1] / across, matrix[4] / down,
                                                                matrix[2] / across, matrix[5] / down},
                                            {3, 2})
                           .to(dtype)
                           .to(image.platform());
  const Series grid = places.matmul(theta).reshape({1, rows, columns, 2}).expand({images, rows, columns, 2});

  // A plane of ones warped with the image says how much of each output pixel came from inside it.
  const bool fill = !options.fill.empty();
  if (fill) values = values.unite({::pluss::series::ones({images, 1, height, width}, config)}, 1);
  SampleOptions how;
  how.mode = options.mode;
  Series out = grid_sample(values, grid, how);
  if (fill) {
    const Series mask = out.slice(1, channels, channels + 1);
    out = out.slice(1, 0, channels);
    const Series colour = ::pluss::make_series(options.fill, {1, static_cast<std::int64_t>(options.fill.size()), 1, 1})
                              .to(dtype)
                              .to(image.platform());
    out = options.mode == InterpolationMode::Nearest
              ? ::pluss::series::where(mask.lt(0.5), colour.expand(out.sizes()), out)
              : out.sub(colour).mul(mask).add(colour);
  }
  if (!floating) out = to_dtype(out.round(), image.scalar_type());
  return out.reshape(shape);
}

// Quarter turns move pixels and need no sampling.
Series quarter_turns(const Series& image, int turns) {
  const std::int64_t rows = image.dim() - 2, columns = image.dim() - 1;
  if (turns == 1) return image.flip(columns).transpose(rows, columns).contiguous();
  if (turns == 2) return image.flip(rows).flip(columns);
  return image.transpose(rows, columns).flip(columns).contiguous();
}

// The size that holds the whole turned image, as Pillow does.
std::array<std::int64_t, 2> turned_size(const std::array<double, 6>& matrix, std::int64_t rows, std::int64_t columns) {
  const float half_w = 0.5f * static_cast<float>(columns), half_h = 0.5f * static_cast<float>(rows);
  std::array<std::int64_t, 2> size{};
  for (int axis = 0; axis < 2; ++axis) {  // 0: height, 1: width
    const int row = axis == 0 ? 1 : 0;
    const float a = static_cast<float>(matrix[3 * row]), b = static_cast<float>(matrix[3 * row + 1]);
    const float c = static_cast<float>(matrix[3 * row + 2]);
    float low = 0.0f, high = 0.0f;
    bool first = true;
    for (const float x : {-half_w, half_w}) {
      for (const float y : {-half_h, half_h}) {
        const float at = x * a + y * b + c;
        low = first ? at : std::min(low, at);
        high = first ? at : std::max(high, at);
        first = false;
      }
    }
    const float half = axis == 0 ? half_h : half_w;
    constexpr float kTolerance = 1e-4f;  // so that a rounding error does not add a pixel
    const float top = std::ceil(std::trunc((high + half) / kTolerance) * kTolerance);
    const float bottom = std::floor(std::trunc((low + half) / kTolerance) * kTolerance);
    size[axis] = static_cast<std::int64_t>(top - bottom);
  }
  return size;
}

}  // namespace

Series rotate(const Series& image, double angle, const WarpOptions& options) {
  check_warp(image, options, "rotate");
  angle = std::fmod(angle, 360.0);
  if (angle < 0) angle += 360.0;
  const std::int64_t rows = detail::height_of(image), columns = detail::width_of(image);
  if (!options.center) {
    if (angle == 0.0) return image.clone();
    if (angle == 180.0) return quarter_turns(image, 2);
    if (options.expand || rows == columns) {
      if (angle == 90.0) return quarter_turns(image, 1);
      if (angle == 270.0) return quarter_turns(image, 3);
    }
  }
  const std::array<double, 6> matrix =
      inverse_matrix(from_middle(rows, columns, options.center), -angle, {0.0, 0.0}, 1.0, {0.0, 0.0});
  const std::array<std::int64_t, 2> size =
      options.expand ? turned_size(matrix, rows, columns) : std::array<std::int64_t, 2>{rows, columns};
  return warp(image, matrix, size[0], size[1], options);
}

Series affine(const Series& image, double angle, std::array<double, 2> translate, double scale,
              std::array<double, 2> shear, const WarpOptions& options) {
  check_warp(image, options, "affine");
  PLUSS_CHECK(scale > 0.0, "insight::affine: the scale must be positive");
  PLUSS_CHECK(!options.expand, "insight::affine: expand applies to rotate only");
  const std::array<double, 6> matrix =
      inverse_matrix(from_middle(detail::height_of(image), detail::width_of(image), options.center), angle, translate, scale, shear);
  return warp(image, matrix, detail::height_of(image), detail::width_of(image), options);
}

namespace {

void check_boxes(const Boxes& boxes, const char* op) {
  PLUSS_CHECK(boxes.xyxy.defined() && boxes.xyxy.dim() == 2 && boxes.xyxy.size(1) == 4 && boxes.height > 0 &&
                  boxes.width > 0,
              std::string("insight::") + op + ": expected boxes [N, 4] and the size of their picture");
}

// Boxes from the two ends of each axis, cut to a picture of {height, width}.
Boxes boxed(const Series& x1, const Series& y1, const Series& x2, const Series& y2, std::int64_t height,
            std::int64_t width) {
  const auto across = static_cast<double>(width), down = static_cast<double>(height);
  return {::pluss::series::pile(std::vector<Series>{x1.clamp(0.0, across), y1.clamp(0.0, down),
                                                    x2.clamp(0.0, across), y2.clamp(0.0, down)},
                                1),
          height, width};
}

// The boxes around the corners moved by the warp whose inverse `matrix` is, into a picture of {height, width}.
Boxes warped(const Boxes& boxes, const std::array<double, 6>& m, std::int64_t height, std::int64_t width) {
  const double det = m[0] * m[4] - m[1] * m[3];
  const std::array<double, 6> forward{m[4] / det, -m[1] / det, (m[1] * m[5] - m[4] * m[2]) / det,
                                      -m[3] / det, m[0] / det, (m[3] * m[2] - m[0] * m[5]) / det};
  const double half_w = 0.5 * static_cast<double>(boxes.width), half_h = 0.5 * static_cast<double>(boxes.height);
  std::vector<Series> across, down;
  for (const int x_end : {0, 2}) {
    for (const int y_end : {1, 3}) {
      const Series x = boxes.xyxy.select(1, x_end) - half_w, y = boxes.xyxy.select(1, y_end) - half_h;
      across.push_back(x * forward[0] + y * forward[1] + (forward[2] + 0.5 * static_cast<double>(width)));
      down.push_back(x * forward[3] + y * forward[4] + (forward[5] + 0.5 * static_cast<double>(height)));
    }
  }
  const Series xs = ::pluss::series::pile(across, 1), ys = ::pluss::series::pile(down, 1);
  return boxed(xs.amin(1), ys.amin(1), xs.amax(1), ys.amax(1), height, width);
}

}  // namespace

Boxes resize(const Boxes& boxes, std::array<std::int64_t, 2> size, ResizeOptions) {
  check_boxes(boxes, "resize");
  PLUSS_CHECK(size[0] > 0 && size[1] > 0, "insight::resize: the output size must be positive");
  const double across = static_cast<double>(size[1]) / static_cast<double>(boxes.width);
  const double down = static_cast<double>(size[0]) / static_cast<double>(boxes.height);
  const Series& b = boxes.xyxy;
  return boxed(b.select(1, 0) * across, b.select(1, 1) * down, b.select(1, 2) * across, b.select(1, 3) * down, size[0],
               size[1]);
}

Boxes resize(const Boxes& boxes, std::int64_t size, ResizeOptions options, std::optional<std::int64_t> max_size) {
  check_boxes(boxes, "resize");
  return resize(boxes, edge_size(boxes.height, boxes.width, size, max_size), options);
}

Boxes crop(const Boxes& boxes, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width) {
  check_boxes(boxes, "crop");
  PLUSS_CHECK(height > 0 && width > 0, "insight::crop: the window must be positive");
  const Series& b = boxes.xyxy;
  const auto x = static_cast<double>(left), y = static_cast<double>(top);
  return boxed(b.select(1, 0) - x, b.select(1, 1) - y, b.select(1, 2) - x, b.select(1, 3) - y, height, width);
}

Boxes center_crop(const Boxes& boxes, std::array<std::int64_t, 2> size) {
  check_boxes(boxes, "center_crop");
  const auto [top, left] = centred_corner(boxes.height, boxes.width, size);
  return crop(boxes, top, left, size[0], size[1]);
}

Boxes resized_crop(const Boxes& boxes, std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width,
                   std::array<std::int64_t, 2> size, ResizeOptions options) {
  return resize(crop(boxes, top, left, height, width), size, options);
}

Boxes hflip(const Boxes& boxes) {
  check_boxes(boxes, "hflip");
  const Series& b = boxes.xyxy;
  const auto across = static_cast<double>(boxes.width);
  return boxed(b.select(1, 2) * -1.0 + across, b.select(1, 1), b.select(1, 0) * -1.0 + across, b.select(1, 3),
               boxes.height, boxes.width);
}

Boxes vflip(const Boxes& boxes) {
  check_boxes(boxes, "vflip");
  const Series& b = boxes.xyxy;
  const auto down = static_cast<double>(boxes.height);
  return boxed(b.select(1, 0), b.select(1, 3) * -1.0 + down, b.select(1, 2), b.select(1, 1) * -1.0 + down, boxes.height,
               boxes.width);
}

Boxes rotate(const Boxes& boxes, double angle, const WarpOptions& options) {
  check_boxes(boxes, "rotate");
  const std::array<double, 6> matrix = inverse_matrix(from_middle(boxes.height, boxes.width, options.center), -angle,
                                                      {0.0, 0.0}, 1.0, {0.0, 0.0});
  const std::array<std::int64_t, 2> size = options.expand
                                               ? turned_size(matrix, boxes.height, boxes.width)
                                               : std::array<std::int64_t, 2>{boxes.height, boxes.width};
  return warped(boxes, matrix, size[0], size[1]);
}

Boxes affine(const Boxes& boxes, double angle, std::array<double, 2> translate, double scale,
             std::array<double, 2> shear, const WarpOptions& options) {
  check_boxes(boxes, "affine");
  PLUSS_CHECK(scale > 0.0, "insight::affine: the scale must be positive");
  const std::array<double, 6> matrix =
      inverse_matrix(from_middle(boxes.height, boxes.width, options.center), angle, translate, scale, shear);
  return warped(boxes, matrix, boxes.height, boxes.width);
}

}  // namespace pluss::ai::insight
