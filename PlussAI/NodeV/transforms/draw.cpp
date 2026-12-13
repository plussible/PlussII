// Shapes are turned into masks on the CPU; the mask is then blended into the image on the image's own device.

#include <pluss/ai/insight/draw.h>

#include "../core/image.h"
#include "font.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>

namespace pluss::ai::insight::draw {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

// The colours masks() cycles through: far apart in hue, readable over photographs.
const std::vector<std::vector<double>> kDistinct{{230, 25, 75},  {60, 180, 75},  {0, 130, 200},  {245, 130, 48},
                                                 {145, 30, 180}, {70, 240, 240}, {240, 50, 230}, {210, 245, 60},
                                                 {250, 190, 212}, {0, 128, 128}, {170, 110, 40}, {128, 0, 0}};

double full_scale(ScalarType dtype) {
  if (dtype == ScalarType::UInt8) return 255.0;
  if (dtype == ScalarType::UInt16) return 65535.0;
  return 1.0;
}

void check_canvas(const Series& image, const char* op) {
  PLUSS_CHECK(image.defined() && image.dim() == 3,
              std::string("insight::draw::") + op + ": expected an image shaped [channels, height, width]");
}

// A mask of the pixels whose centre (x, y) `inside` accepts, looking only between `low` and `high`.
Series rasterize(const Series& image, Point low, Point high, const std::function<bool(double, double)>& inside) {
  const std::int64_t height = image.size(1);
  const std::int64_t width = image.size(2);
  Series mask = detail::blank({height, width}, ScalarType::Bool);
  bool* at = reinterpret_cast<bool*>(mask.raw_data());
  std::fill_n(at, height * width, false);
  const auto first = [](double v, std::int64_t limit) {
    return static_cast<std::int64_t>(std::clamp(std::floor(v), 0.0, static_cast<double>(limit)));
  };
  for (std::int64_t y = first(low.y, height); y < first(high.y + 1, height); ++y) {
    for (std::int64_t x = first(low.x, width); x < first(high.x + 1, width); ++x) {
      at[y * width + x] = inside(static_cast<double>(x) + 0.5, static_cast<double>(y) + 0.5);
    }
  }
  return mask;
}

double distance_to_segment(double x, double y, Point a, Point b) {
  const double dx = b.x - a.x;
  const double dy = b.y - a.y;
  const double length = dx * dx + dy * dy;
  const double t = length > 0 ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / length, 0.0, 1.0) : 0.0;
  return std::hypot(x - a.x - t * dx, y - a.y - t * dy);
}

std::pair<Point, Point> bounds(const std::vector<Point>& points, double margin) {
  Point low = points.front();
  Point high = points.front();
  for (const Point& p : points) {
    PLUSS_CHECK(std::isfinite(p.x) && std::isfinite(p.y), "insight::draw: a point is not a finite number");
    low = {std::min(low.x, p.x), std::min(low.y, p.y)};
    high = {std::max(high.x, p.x), std::max(high.y, p.y)};
  }
  return {{low.x - margin, low.y - margin}, {high.x + margin, high.y + margin}};
}

// A letter takes its own pixels and one of space to its right; lines have one below.
constexpr std::int64_t kAdvance = font::kWidth + 1;
constexpr std::int64_t kLineStep = font::kHeight + 1;
constexpr std::int64_t kTagMargin = 1;  // pixels of the tag around a name, at scale 1
// Perceived brightness of red, green and blue (ITU-R BT.601).
constexpr std::array<double, 3> kBrightness{0.299, 0.587, 0.114};

// The lines of `words`, with one '?' for each character outside printable ASCII (a UTF-8 character is one).
std::vector<std::string> lines_of(const std::string& words) {
  std::vector<std::string> lines(1);
  for (const char c : words) {
    const auto byte = static_cast<unsigned char>(c);
    if (c == '\n') {
      lines.emplace_back();
    } else if ((byte & 0xC0) == 0x80) {
      continue;  // a following byte of a UTF-8 character already counted
    } else {
      lines.back() += c >= font::kFirst && c <= font::kLast ? c : '?';
    }
  }
  return lines;
}

// Sets the pixels of `words` in a [height, width] Bool buffer; what falls outside is left out.
void write(bool* at, std::int64_t height, std::int64_t width, const std::string& words, std::int64_t left,
           std::int64_t top, std::int64_t scale) {
  const std::vector<std::string> lines = lines_of(words);
  for (std::size_t row = 0; row < lines.size(); ++row) {
    for (std::size_t place = 0; place < lines[row].size(); ++place) {
      const auto& glyph = font::kGlyphs[static_cast<std::size_t>(lines[row][place] - font::kFirst)];
      const std::int64_t x0 = left + static_cast<std::int64_t>(place) * kAdvance * scale;
      const std::int64_t y0 = top + static_cast<std::int64_t>(row) * kLineStep * scale;
      for (std::int64_t y = std::max<std::int64_t>(y0, 0); y < std::min(y0 + font::kHeight * scale, height); ++y) {
        for (std::int64_t x = std::max<std::int64_t>(x0, 0); x < std::min(x0 + font::kWidth * scale, width); ++x) {
          if ((glyph[static_cast<std::size_t>((x - x0) / scale)] >> ((y - y0) / scale)) & 1) at[y * width + x] = true;
        }
      }
    }
  }
}

Series nothing_marked(const Series& image) {
  Series mask = detail::blank({image.size(1), image.size(2)}, ScalarType::Bool);
  std::fill_n(reinterpret_cast<bool*>(mask.raw_data()), mask.numel(), false);
  return mask;
}

// Pixels within half a width of the path.
Series stroke(const Series& image, const std::vector<Point>& points, double width, bool closed) {
  const auto [low, high] = bounds(points, width);
  const std::size_t segments = points.size() == 1 ? 1 : points.size() - (closed ? 0 : 1);
  return rasterize(image, low, high, [&](double x, double y) {
    for (std::size_t i = 0; i < segments; ++i) {
      if (distance_to_segment(x, y, points[i], points[(i + 1) % points.size()]) <= width / 2) return true;
    }
    return false;
  });
}

}  // namespace

Series paint(const Series& image, const Series& mask, const Style& style) {
  check_canvas(image, "paint");
  PLUSS_CHECK(mask.defined() && mask.dim() == 2 && mask.size(0) == image.size(1) && mask.size(1) == image.size(2),
              "insight::draw::paint: the mask must be [height, width] of the image");
  PLUSS_CHECK(mask.scalar_type() == ScalarType::Bool, "insight::draw::paint: expected a Bool mask");
  PLUSS_CHECK(style.opacity >= 0 && style.opacity <= 1, "insight::draw::paint: opacity must be between 0 and 1");
  const std::int64_t channels = image.size(0);
  const auto given = static_cast<std::int64_t>(style.color.size());
  PLUSS_CHECK(given == 0 || given == 1 || given == channels,
              "insight::draw::paint: give one colour value or one per channel");

  const ScalarType dtype = image.scalar_type();
  const bool floating = dtype == ScalarType::Float32 || dtype == ScalarType::Float64;
  const ScalarType working = floating ? dtype : ScalarType::Float32;
  std::vector<double> values(static_cast<std::size_t>(channels), given == 0 ? full_scale(dtype) : style.color.front());
  if (given == channels) values = style.color;
  const Series color = ::pluss::series::make(values).to(working).to(image.platform()).reshape({channels, 1, 1});
  const Series weight = mask.to(image.platform()).to(working).unsqueeze(0).mul(style.opacity);
  const Series under = floating ? image : image.to(working);
  const Series blended = under + (color - under) * weight;
  return floating ? blended.contiguous() : blended.add(0.5).clamp(0, full_scale(dtype)).to(dtype).contiguous();
}

Series polygon(const Series& image, const std::vector<Point>& points, const Style& style) {
  check_canvas(image, "polygon");
  PLUSS_CHECK(points.size() >= 3, "insight::draw::polygon: a polygon has at least three points");
  if (style.width > 0) return paint(image, stroke(image, points, style.width, true), style);
  const auto [low, high] = bounds(points, 0);
  const Series mask = rasterize(image, low, high, [&](double x, double y) {
    bool inside = false;
    for (std::size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
      const Point& a = points[i];
      const Point& b = points[j];
      if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y)) inside = !inside;
    }
    return inside;
  });
  return paint(image, mask, style);
}

Series line(const Series& image, const std::vector<Point>& points, const Style& style) {
  check_canvas(image, "line");
  PLUSS_CHECK(!points.empty(), "insight::draw::line: no points");
  return paint(image, stroke(image, points, style.width > 0 ? style.width : 1.0, false), style);
}

Series ellipse(const Series& image, Point centre, double radius_x, double radius_y, const Style& style) {
  check_canvas(image, "ellipse");
  PLUSS_CHECK(radius_x > 0 && radius_y > 0, "insight::draw::ellipse: the radii must be positive");
  const auto within = [&](double x, double y, double rx, double ry) {
    const double u = (x - centre.x) / rx;
    const double v = (y - centre.y) / ry;
    return u * u + v * v <= 1.0;
  };
  const double hole_x = radius_x - style.width;
  const double hole_y = radius_y - style.width;
  const bool ring = style.width > 0 && hole_x > 0 && hole_y > 0;
  const Series mask = rasterize(image, {centre.x - radius_x, centre.y - radius_y},
                                {centre.x + radius_x, centre.y + radius_y}, [&](double x, double y) {
                                  return within(x, y, radius_x, radius_y) && !(ring && within(x, y, hole_x, hole_y));
                                });
  return paint(image, mask, style);
}

Series boxes(const Series& image, const Series& boxes, const Style& style) {
  check_canvas(image, "boxes");
  PLUSS_CHECK(boxes.defined() && boxes.dim() == 2 && boxes.size(1) == 4,
              "insight::draw::boxes: expected boxes shaped [N, 4] as left, top, right, bottom");
  if (boxes.size(0) == 0) return image.clone();
  const std::vector<double> corners =
      boxes.to(::pluss::pCPU).to(ScalarType::Float64).contiguous().reshape({boxes.numel()}).items<double>();
  Series covered = nothing_marked(image);
  bool* at = reinterpret_cast<bool*>(covered.raw_data());
  for (std::size_t i = 0; i < corners.size(); i += 4) {
    const double left = corners[i];
    const double top = corners[i + 1];
    const double right = corners[i + 2];
    const double bottom = corners[i + 3];
    PLUSS_CHECK(std::isfinite(left + top + right + bottom) && right >= left && bottom >= top,
                "insight::draw::boxes: each box needs right >= left and bottom >= top");
    const double w = style.width > 0 ? style.width : std::numeric_limits<double>::infinity();
    const Series one = rasterize(image, {left, top}, {right, bottom}, [&](double x, double y) {
      const bool inside = x >= left && x < right && y >= top && y < bottom;
      return inside && (x < left + w || x >= right - w || y < top + w || y >= bottom - w);
    });
    const bool* add = reinterpret_cast<const bool*>(one.raw_data());
    for (std::int64_t p = 0; p < covered.numel(); ++p) at[p] = at[p] || add[p];
  }
  return paint(image, covered, style);
}

Point text_size(const std::string& words, std::int64_t scale) {
  PLUSS_CHECK(scale > 0, "insight::draw::text_size: scale must be positive");
  const std::vector<std::string> lines = lines_of(words);
  std::size_t longest = 0;
  for (const std::string& line : lines) longest = std::max(longest, line.size());
  if (longest == 0) return {0, 0};
  const auto rows = static_cast<std::int64_t>(lines.size());
  return {static_cast<double>((static_cast<std::int64_t>(longest) * kAdvance - 1) * scale),
          static_cast<double>((rows * kLineStep - 1) * scale)};
}

Series text(const Series& image, const std::string& words, Point at, const Style& style, std::int64_t scale) {
  check_canvas(image, "text");
  PLUSS_CHECK(scale > 0, "insight::draw::text: scale must be positive");
  PLUSS_CHECK(std::isfinite(at.x) && std::isfinite(at.y), "insight::draw::text: the place is not a finite number");
  Series mask = nothing_marked(image);
  write(reinterpret_cast<bool*>(mask.raw_data()), image.size(1), image.size(2), words, std::llround(at.x),
        std::llround(at.y), scale);
  return paint(image, mask, style);
}

Series labelled_boxes(const Series& image, const Series& boxes, const std::vector<std::string>& names,
                      const Style& style, std::int64_t scale) {
  check_canvas(image, "labelled_boxes");
  PLUSS_CHECK(boxes.defined() && boxes.dim() == 2 && boxes.size(1) == 4 &&
                  static_cast<std::int64_t>(names.size()) == boxes.size(0),
              "insight::draw::labelled_boxes: expected boxes shaped [N, 4] and a name for each");
  PLUSS_CHECK(scale > 0, "insight::draw::labelled_boxes: scale must be positive");
  Series out = draw::boxes(image, boxes, style);
  if (names.empty()) return out;
  const std::vector<double> corners =
      boxes.to(::pluss::pCPU).to(ScalarType::Float64).contiguous().reshape({boxes.numel()}).items<double>();
  const std::int64_t height = image.size(1), width = image.size(2);
  Series tags = nothing_marked(image), letters = nothing_marked(image);
  bool* tag = reinterpret_cast<bool*>(tags.raw_data());
  bool* letter = reinterpret_cast<bool*>(letters.raw_data());
  for (std::size_t i = 0; i < names.size(); ++i) {
    const Point size = text_size(names[i], scale);
    if (size.x == 0) continue;
    const std::int64_t margin = kTagMargin * scale;
    const std::int64_t wide = static_cast<std::int64_t>(size.x) + 2 * margin;
    const std::int64_t tall = static_cast<std::int64_t>(size.y) + 2 * margin;
    // Above the box when it fits there, and moved left when it would run off the right edge.
    std::int64_t left = std::llround(corners[4 * i]);
    std::int64_t top = std::llround(corners[4 * i + 1]) - tall;
    if (top < 0) top = std::llround(corners[4 * i + 1]);
    if (left + wide > width) left = std::max<std::int64_t>(width - wide, 0);
    for (std::int64_t y = std::max<std::int64_t>(top, 0); y < std::min(top + tall, height); ++y) {
      for (std::int64_t x = std::max<std::int64_t>(left, 0); x < std::min(left + wide, width); ++x) {
        tag[y * width + x] = true;
        letter[y * width + x] = false;  // a later tag covers an earlier name
      }
    }
    write(letter, height, width, names[i], left + margin, top + margin, scale);
  }

  const double full = full_scale(image.scalar_type());
  const auto& color = style.color;
  double bright = full;
  if (color.size() == 1) bright = color.front();
  if (color.size() >= kBrightness.size()) {
    bright = kBrightness[0] * color[0] + kBrightness[1] * color[1] + kBrightness[2] * color[2];
  }
  out = paint(out, tags, {.color = color, .opacity = style.opacity});
  return paint(out, letters, {.color = {bright > full / 2 ? 0.0 : full}, .opacity = style.opacity});
}

Series masks(const Series& image, const Series& masks, double opacity, const std::vector<std::vector<double>>& colors) {
  check_canvas(image, "masks");
  PLUSS_CHECK(masks.defined() && masks.dim() == 3, "insight::draw::masks: expected masks shaped [N, height, width]");
  PLUSS_CHECK(colors.empty() || static_cast<std::int64_t>(colors.size()) >= masks.size(0),
              "insight::draw::masks: give a colour for every mask, or none");
  Series out = image.clone();
  const double scale = full_scale(image.scalar_type()) / 255.0;
  for (std::int64_t i = 0; i < masks.size(0); ++i) {
    Style style{.opacity = opacity};
    if (!colors.empty()) {
      style.color = colors[static_cast<std::size_t>(i)];
    } else {
      style.color = kDistinct[static_cast<std::size_t>(i) % kDistinct.size()];
      for (double& v : style.color) v *= scale;
      if (image.size(0) == 1) style.color.resize(1);
    }
    out = paint(out, masks.select(0, i).contiguous(), style);
  }
  return out;
}

Series grid(const Series& images, std::int64_t columns, std::int64_t padding, double fill) {
  PLUSS_CHECK(images.defined() && images.dim() == 4 && images.size(0) > 0,
              "insight::draw::grid: expected pictures shaped [N, channels, height, width]");
  PLUSS_CHECK(columns > 0 && padding >= 0, "insight::draw::grid: columns must be positive and padding not negative");
  const std::int64_t count = images.size(0);
  const std::int64_t channels = images.size(1);
  const std::int64_t height = images.size(2);
  const std::int64_t width = images.size(3);
  const std::int64_t across = std::min(columns, count);
  const std::int64_t down = (count + across - 1) / across;
  const auto block = [&](std::int64_t h, std::int64_t w) {
    return ::pluss::series::make(std::vector<double>(static_cast<std::size_t>(channels * h * w), fill))
        .to(images.scalar_type())
        .to(images.platform())
        .reshape({channels, h, w});
  };
  // Padding is joined in only where there is any, so that padding 0 needs no empty pieces.
  const auto joined = [&](std::vector<Series> parts, const Series& gap, std::int64_t axis) {
    std::vector<Series> all;
    for (const Series& part : parts) {
      if (padding > 0) all.push_back(gap);
      all.push_back(part);
    }
    if (padding > 0) all.push_back(gap);
    return ::pluss::series::unite(all, axis);
  };
  std::vector<Series> rows;
  for (std::int64_t r = 0; r < down; ++r) {
    std::vector<Series> cells;
    for (std::int64_t c = 0; c < across; ++c) {
      const std::int64_t i = r * across + c;
      cells.push_back(i < count ? images.select(0, i).contiguous() : block(height, width));
    }
    rows.push_back(joined(std::move(cells), padding > 0 ? block(height, padding) : Series(), 2));
  }
  const std::int64_t row_width = across * width + (across + 1) * padding;
  return joined(std::move(rows), padding > 0 ? block(padding, row_width) : Series(), 1).contiguous();
}

}  // namespace pluss::ai::insight::draw
