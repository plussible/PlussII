#include "raster.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <numbers>

namespace pluss::pl::raster {
namespace {

constexpr int kSamplesPerRow = 5;     // lines tested in each row of pixels; along a line the coverage is exact
constexpr int kCurveSteps = 8;        // straight pieces for each curve of a glyph
constexpr double kPiecePixels = 1.5;  // the length of one side of a round join or end
constexpr int kMinSides = 8;

// ---- the font -------------------------------------------------------------------------------------------------------

constexpr unsigned char kFont[] = {
#include "raster_font.inc"
};

[[nodiscard]] std::uint32_t u8(std::size_t at) { return kFont[at]; }
[[nodiscard]] std::uint32_t u16(std::size_t at) { return u8(at) << 8U | u8(at + 1); }
[[nodiscard]] std::int32_t s16(std::size_t at) { return static_cast<std::int16_t>(u16(at)); }
[[nodiscard]] std::uint32_t u32(std::size_t at) { return u16(at) << 16U | u16(at + 2); }

struct Font {
  std::size_t head{0}, maxp{0}, hhea{0}, hmtx{0}, cmap{0}, loca{0}, glyf{0};
  double units_per_em{1000.0};
  bool long_offsets{false};
  std::uint32_t glyphs{0}, metrics{0};

  Font() {
    const std::uint32_t tables = u16(4);
    for (std::uint32_t i = 0; i < tables; ++i) {
      const std::size_t record = 12 + 16 * static_cast<std::size_t>(i);
      const std::string_view tag(reinterpret_cast<const char*>(kFont + record), 4);
      const std::size_t at = u32(record + 8);
      if (tag == "head") head = at;
      if (tag == "maxp") maxp = at;
      if (tag == "hhea") hhea = at;
      if (tag == "hmtx") hmtx = at;
      if (tag == "cmap") cmap = at;
      if (tag == "loca") loca = at;
      if (tag == "glyf") glyf = at;
    }
    units_per_em = u16(head + 18);
    long_offsets = u16(head + 50) != 0;
    glyphs = u16(maxp + 4);
    metrics = u16(hhea + 34);
    // The character map of the first 65536 characters, as segments ("format 4").
    const std::uint32_t maps = u16(cmap + 2);
    for (std::uint32_t i = 0; i < maps; ++i) {
      const std::size_t table = cmap + u32(cmap + 4 + 8 * static_cast<std::size_t>(i) + 4);
      if (u16(table) == 4) {
        cmap = table;
        break;
      }
    }
  }

  [[nodiscard]] std::uint32_t glyph_of(std::uint32_t character) const {
    if (character > 0xFFFFU) return 0;
    const std::size_t segments = u16(cmap + 6) / 2;
    const std::size_t ends = cmap + 14, starts = ends + 2 * segments + 2, deltas = starts + 2 * segments, offsets = deltas + 2 * segments;
    for (std::size_t i = 0; i < segments; ++i) {
      if (character > u16(ends + 2 * i)) continue;
      const std::uint32_t first = u16(starts + 2 * i);
      if (character < first) return 0;
      const std::uint32_t offset = u16(offsets + 2 * i);
      if (offset == 0) return (character + u16(deltas + 2 * i)) & 0xFFFFU;
      const std::uint32_t glyph = u16(offsets + 2 * i + offset + 2 * (character - first));
      return glyph == 0 ? 0 : (glyph + u16(deltas + 2 * i)) & 0xFFFFU;
    }
    return 0;
  }

  [[nodiscard]] double advance(std::uint32_t glyph) const { return u16(hmtx + 4 * std::min(glyph, metrics - 1)); }

  // Appends the glyph's outline, in font units (y upwards), moved by (dx, dy).
  void outline(std::uint32_t glyph, double dx, double dy, Rings& out, int depth = 0) const {
    if (glyph >= glyphs || depth > 4) return;
    const auto offset_of = [&](std::uint32_t g) -> std::size_t {
      return long_offsets ? u32(loca + 4 * static_cast<std::size_t>(g)) : 2 * static_cast<std::size_t>(u16(loca + 2 * static_cast<std::size_t>(g)));
    };
    const std::size_t begin = offset_of(glyph);
    if (offset_of(glyph + 1) <= begin) return;  // a space has no outline
    const std::size_t at = glyf + begin;
    const std::int32_t contours = s16(at);
    if (contours < 0) {  // built from other glyphs
      std::size_t part = at + 10;
      for (std::uint32_t flags = 0x20; (flags & 0x20U) != 0;) {
        flags = u16(part);
        const std::uint32_t child = u16(part + 2);
        part += 4;
        const bool words = (flags & 0x1U) != 0, offsets = (flags & 0x2U) != 0;
        const double x = offsets ? (words ? s16(part) : static_cast<std::int8_t>(u8(part))) : 0.0;
        const double y = offsets ? (words ? s16(part + 2) : static_cast<std::int8_t>(u8(part + 1))) : 0.0;
        part += words ? 4 : 2;
        part += (flags & 0x8U) != 0 ? 2 : (flags & 0x40U) != 0 ? 4 : (flags & 0x80U) != 0 ? 8 : 0;
        outline(child, dx + x, dy + y, out, depth + 1);
      }
      return;
    }
    const auto count = static_cast<std::size_t>(contours);
    const std::size_t ends = at + 10;
    const std::size_t points = count == 0 ? 0 : u16(ends + 2 * (count - 1)) + 1U;
    std::size_t cursor = ends + 2 * count;
    cursor += 2 + u16(cursor);  // instructions
    std::vector<std::uint8_t> flags;
    flags.reserve(points);
    while (flags.size() < points) {
      const auto flag = static_cast<std::uint8_t>(u8(cursor++));
      flags.push_back(flag);
      if ((flag & 0x8U) != 0) {
        for (std::uint32_t n = u8(cursor++); n > 0 && flags.size() < points; --n) flags.push_back(flag);
      }
    }
    const auto coordinates = [&](std::uint8_t is_short, std::uint8_t same_or_positive) {
      std::vector<double> values(points);
      double value = 0.0;
      for (std::size_t i = 0; i < points; ++i) {
        if ((flags[i] & is_short) != 0) {
          const double step = u8(cursor++);
          value += (flags[i] & same_or_positive) != 0 ? step : -step;
        } else if ((flags[i] & same_or_positive) == 0) {
          value += s16(cursor);
          cursor += 2;
        }
        values[i] = value;
      }
      return values;
    };
    const std::vector<double> xs = coordinates(0x2, 0x10);
    const std::vector<double> ys = coordinates(0x4, 0x20);

    std::size_t first = 0;
    for (std::size_t c = 0; c < count; ++c) {
      const std::size_t last = u16(ends + 2 * c);
      const std::size_t n = last + 1 - first;
      const auto point = [&](std::size_t i) { return Point{xs[first + i % n] + dx, ys[first + i % n] + dy}; };
      const auto on = [&](std::size_t i) { return (flags[first + i % n] & 0x1U) != 0; };
      const auto middle = [](Point a, Point b) { return Point{(a.x + b.x) / 2, (a.y + b.y) / 2}; };
      // Two control points in a row have an on-curve point half way between them.
      std::size_t begin_at = 0;
      while (begin_at < n && !on(begin_at)) ++begin_at;
      const Point start = begin_at < n ? point(begin_at) : middle(point(0), point(1));
      if (begin_at >= n) begin_at = 0;
      std::vector<Point> ring{start};
      Point current = start, control{};
      bool pending = false;
      const auto curve_to = [&](Point to) {
        for (int s = 1; s <= kCurveSteps; ++s) {
          const double t = static_cast<double>(s) / kCurveSteps, u = 1.0 - t;
          ring.push_back({u * u * current.x + 2 * u * t * control.x + t * t * to.x,
                          u * u * current.y + 2 * u * t * control.y + t * t * to.y});
        }
        current = to;
      };
      for (std::size_t step = 1; step <= n; ++step) {
        const std::size_t i = begin_at + step;
        const Point next = step == n ? start : point(i);
        const bool next_on = step == n ? true : on(i);
        if (next_on) {
          if (pending) {
            curve_to(next);
          } else {
            ring.push_back(next);
            current = next;
          }
          pending = false;
        } else {
          if (pending) curve_to(middle(control, next));
          control = next;
          pending = true;
        }
      }
      out.push_back(std::move(ring));
      first = last + 1;
    }
  }
};

[[nodiscard]] const Font& font() {
  static const Font loaded;
  return loaded;
}

// The next character of UTF-8 text; a byte that starts none is read as the replacement sign.
[[nodiscard]] std::uint32_t next_character(std::string_view text, std::size_t& at) {
  const auto lead = static_cast<unsigned char>(text[at++]);
  if (lead < 0x80U) return lead;
  const int more = lead >= 0xF0U ? 3 : lead >= 0xE0U ? 2 : lead >= 0xC0U ? 1 : 0;
  if (more == 0) return 0xFFFDU;
  std::uint32_t value = lead & (0x3FU >> more);
  for (int i = 0; i < more; ++i) {
    if (at >= text.size() || (static_cast<unsigned char>(text[at]) & 0xC0U) != 0x80U) return 0xFFFDU;
    value = value << 6U | (static_cast<unsigned char>(text[at++]) & 0x3FU);
  }
  return value;
}

// A closed ring turned the one way round, so that overlapping pieces of a stroke add up instead of cancelling.
void add_ring(Rings& rings, std::vector<Point> ring) {
  double twice_area = 0.0;
  for (std::size_t i = 0; i < ring.size(); ++i) {
    const Point& a = ring[i];
    const Point& b = ring[(i + 1) % ring.size()];
    twice_area += a.x * b.y - b.x * a.y;
  }
  if (twice_area < 0.0) std::reverse(ring.begin(), ring.end());
  rings.push_back(std::move(ring));
}

// ---- PNG ------------------------------------------------------------------------------------------------------------

[[nodiscard]] std::uint32_t crc_of(const std::string& bytes) {
  static const auto table = [] {
    std::array<std::uint32_t, 256> t{};
    for (std::uint32_t n = 0; n < 256; ++n) {
      std::uint32_t c = n;
      for (int k = 0; k < 8; ++k) c = (c & 1U) != 0 ? 0xEDB88320U ^ (c >> 1U) : c >> 1U;
      t[n] = c;
    }
    return t;
  }();
  std::uint32_t crc = 0xFFFFFFFFU;
  for (const char byte : bytes) crc = table[(crc ^ static_cast<unsigned char>(byte)) & 0xFFU] ^ (crc >> 8U);
  return crc ^ 0xFFFFFFFFU;
}

void big_endian(std::string& out, std::uint32_t value) {
  for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<char>((value >> static_cast<unsigned>(shift)) & 0xFFU));
}

void chunk(std::string& png, const char* name, const std::string& data) {
  big_endian(png, static_cast<std::uint32_t>(data.size()));
  const std::string body = name + data;
  png += body;
  big_endian(png, crc_of(body));
}

// One deflate block with the fixed codes, compressing runs of one byte. Plots are mostly flat colour, and after each row
// has had the row above taken from it they are mostly runs of zero, so this is all they need.
[[nodiscard]] std::string deflate_runs(const std::vector<std::uint8_t>& in) {
  std::string out;
  std::uint32_t held = 0;
  int used = 0;
  const auto bits = [&](std::uint32_t value, int count) {  // least significant first
    held |= value << used;
    used += count;
    while (used >= 8) {
      out.push_back(static_cast<char>(held & 0xFFU));
      held >>= 8U;
      used -= 8;
    }
  };
  const auto code = [&](std::uint32_t value, int count) {  // Huffman codes go most significant first
    std::uint32_t turned = 0;
    for (int i = 0; i < count; ++i) turned |= ((value >> i) & 1U) << (count - 1 - i);
    bits(turned, count);
  };
  const auto symbol = [&](std::uint32_t s) {
    if (s < 144) code(0x30 + s, 8);
    else if (s < 256) code(0x190 + s - 144, 9);
    else if (s < 280) code(s - 256, 7);
    else code(0xC0 + s - 280, 8);
  };
  static constexpr int base[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                   31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static constexpr int extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  bits(1, 1);  // the last block
  bits(1, 2);  // fixed codes
  for (std::size_t i = 0; i < in.size();) {
    std::size_t run = 0;
    if (i > 0) {
      while (run < 258 && i + run < in.size() && in[i + run] == in[i - 1]) ++run;
    }
    if (run >= 3) {
      int k = 28;
      while (base[k] > static_cast<int>(run)) --k;
      symbol(static_cast<std::uint32_t>(257 + k));
      bits(static_cast<std::uint32_t>(run) - static_cast<std::uint32_t>(base[k]), extra[k]);
      code(0, 5);  // distance 1
      i += run;
    } else {
      symbol(in[i++]);
    }
  }
  symbol(256);
  if (used > 0) out.push_back(static_cast<char>(held & 0xFFU));
  return out;
}

}  // namespace

Painter::Painter(std::int64_t width, std::int64_t height, double figure_width, double figure_height, Color background)
    : width_(width), height_(height), scale_x_(static_cast<double>(width) / figure_width),
      scale_y_(static_cast<double>(height) / figure_height) {
  // A PNG of a figure is opaque: a see-through background is laid over white.
  const auto channel = [&](double c) {
    return static_cast<std::uint8_t>(std::lround(255.0 * (c * background.alpha + (1.0 - background.alpha))));
  };
  const std::array<std::uint8_t, 3> pixel{channel(background.red), channel(background.green), channel(background.blue)};
  rgb_.resize(static_cast<std::size_t>(width * height) * 3U);
  for (std::size_t i = 0; i < rgb_.size(); ++i) rgb_[i] = pixel[i % 3];
}

void Painter::clip(double x, double y, double width, double height) {
  Box box{x * scale_x_, y * scale_y_, (x + width) * scale_x_, (y + height) * scale_y_};
  if (!clips_.empty()) {
    const Box& outer = clips_.back();
    box = {std::max(box.left, outer.left), std::max(box.top, outer.top), std::min(box.right, outer.right),
           std::min(box.bottom, outer.bottom)};
  }
  clips_.push_back(box);
}

void Painter::unclip() {
  if (!clips_.empty()) clips_.pop_back();
}

void Painter::fill_pixels_(const Rings& rings, Color color) {
  struct Edge {
    double top, bottom, x_at_top, slope;
    int winding;
  };
  const Box page{0.0, 0.0, static_cast<double>(width_), static_cast<double>(height_)};
  Box box = clips_.empty() ? page : clips_.back();
  box = {std::max(box.left, page.left), std::max(box.top, page.top), std::min(box.right, page.right), std::min(box.bottom, page.bottom)};
  if (color.alpha <= 0.0 || box.right <= box.left || box.bottom <= box.top) return;

  std::vector<Edge> edges;
  double lowest = box.top, highest = box.bottom, leftmost = box.right, rightmost = box.left;
  for (const auto& ring : rings) {
    for (std::size_t i = 0; i < ring.size(); ++i) {
      Point a = ring[i], b = ring[(i + 1) % ring.size()];
      if (!std::isfinite(a.x + a.y + b.x + b.y)) continue;
      leftmost = std::min(leftmost, a.x);
      rightmost = std::max(rightmost, a.x);
      if (a.y == b.y) continue;
      const int winding = a.y < b.y ? 1 : -1;
      if (a.y > b.y) std::swap(a, b);
      if (b.y <= box.top || a.y >= box.bottom) continue;
      edges.push_back({a.y, b.y, a.x, (b.x - a.x) / (b.y - a.y), winding});
    }
  }
  if (edges.empty()) return;
  std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) { return a.top < b.top; });
  lowest = std::max(box.top, edges.front().top);
  highest = box.top;
  for (const Edge& e : edges) highest = std::max(highest, std::min(box.bottom, e.bottom));
  const auto first_column = static_cast<std::int64_t>(std::floor(std::max(box.left, leftmost)));
  const auto last_column = static_cast<std::int64_t>(std::ceil(std::min(box.right, rightmost)));
  if (last_column <= first_column) return;

  std::vector<double> coverage(static_cast<std::size_t>(last_column - first_column));
  std::vector<std::pair<double, int>> crossings;
  std::vector<std::size_t> active;
  std::size_t waiting = 0;
  for (auto row = static_cast<std::int64_t>(std::floor(lowest)); row < static_cast<std::int64_t>(std::ceil(highest)); ++row) {
    std::fill(coverage.begin(), coverage.end(), 0.0);
    while (waiting < edges.size() && edges[waiting].top < static_cast<double>(row + 1)) active.push_back(waiting++);
    std::erase_if(active, [&](std::size_t e) { return edges[e].bottom <= static_cast<double>(row); });
    for (int sample = 0; sample < kSamplesPerRow; ++sample) {
      const double y = static_cast<double>(row) + (sample + 0.5) / kSamplesPerRow;
      if (y < box.top || y >= box.bottom) continue;
      crossings.clear();
      for (const std::size_t e : active) {
        const Edge& edge = edges[e];
        if (y >= edge.top && y < edge.bottom) crossings.emplace_back(edge.x_at_top + (y - edge.top) * edge.slope, edge.winding);
      }
      std::sort(crossings.begin(), crossings.end());
      int winding = 0;
      double from = 0.0;
      for (const auto& [x, turn] : crossings) {
        if (winding == 0) from = x;
        winding += turn;
        if (winding != 0) continue;
        const double left = std::max({from, box.left, static_cast<double>(first_column)});
        const double right = std::min({x, box.right, static_cast<double>(last_column)});
        for (auto column = static_cast<std::int64_t>(std::floor(left)); static_cast<double>(column) < right; ++column) {
          const double part = std::min(right, static_cast<double>(column + 1)) - std::max(left, static_cast<double>(column));
          coverage[static_cast<std::size_t>(column - first_column)] += part / kSamplesPerRow;
        }
      }
    }
    for (std::size_t i = 0; i < coverage.size(); ++i) {
      if (coverage[i] <= 0.0) continue;
      const double share = std::min(1.0, coverage[i]) * std::min(1.0, color.alpha);
      std::uint8_t* pixel = rgb_.data() + 3 * (static_cast<std::size_t>(row * width_ + first_column) + i);
      const std::array<double, 3> ink{color.red, color.green, color.blue};
      for (int c = 0; c < 3; ++c) {
        pixel[c] = static_cast<std::uint8_t>(std::lround(static_cast<double>(pixel[c]) * (1.0 - share) + 255.0 * ink[static_cast<std::size_t>(c)] * share));
      }
    }
  }
}

void Painter::fill(const Rings& rings, Color color) {
  Rings pixels = rings;
  for (auto& ring : pixels) {
    for (Point& p : ring) p = {p.x * scale_x_, p.y * scale_y_};
  }
  fill_pixels_(pixels, color);
}

void Painter::stroke(const Rings& lines, bool closed, double width, Color color) {
  const double radius = 0.5 * width * 0.5 * (scale_x_ + scale_y_);
  if (!(radius > 0.0)) return;
  const int sides = std::max(kMinSides, static_cast<int>(std::ceil(2.0 * std::numbers::pi * radius / kPiecePixels)));
  Rings pieces;
  for (const auto& line : lines) {
    std::vector<Point> points;
    for (const Point& p : line) {
      if (std::isfinite(p.x + p.y)) points.push_back({p.x * scale_x_, p.y * scale_y_});
    }
    if (points.empty()) continue;
    if (closed) points.push_back(points.front());
    for (std::size_t i = 0; i < points.size(); ++i) {
      std::vector<Point> round;
      for (int s = 0; s < sides; ++s) {
        const double angle = 2.0 * std::numbers::pi * s / sides;
        round.push_back({points[i].x + radius * std::cos(angle), points[i].y + radius * std::sin(angle)});
      }
      add_ring(pieces, std::move(round));
      if (i + 1 == points.size()) break;
      const double dx = points[i + 1].x - points[i].x, dy = points[i + 1].y - points[i].y;
      const double length = std::hypot(dx, dy);
      if (length <= 0.0) continue;
      const double nx = -dy / length * radius, ny = dx / length * radius;
      add_ring(pieces, {{points[i].x + nx, points[i].y + ny},
                        {points[i + 1].x + nx, points[i + 1].y + ny},
                        {points[i + 1].x - nx, points[i + 1].y - ny},
                        {points[i].x - nx, points[i].y - ny}});
    }
  }
  fill_pixels_(pieces, color);
}

void Painter::text(Point start, std::string_view utf8, double size, double x_scale, Color color, double degrees, Point pivot) {
  const Font& face = font();
  const double unit = size / face.units_per_em;
  const double angle = degrees * std::numbers::pi / 180.0;
  const double cosine = std::cos(angle), sine = std::sin(angle);
  double pen = 0.0;
  Rings glyphs;
  for (std::size_t at = 0; at < utf8.size();) {
    const std::uint32_t glyph = face.glyph_of(next_character(utf8, at));
    Rings outline;
    face.outline(glyph, 0.0, 0.0, outline);
    for (auto& ring : outline) {
      for (Point& p : ring) {
        const double x = start.x + (pen + p.x * unit) * x_scale - pivot.x;
        const double y = start.y - p.y * unit - pivot.y;
        p = {(pivot.x + x * cosine - y * sine) * scale_x_, (pivot.y + x * sine + y * cosine) * scale_y_};
      }
      glyphs.push_back(std::move(ring));
    }
    pen += face.advance(glyph) * unit;
  }
  fill_pixels_(glyphs, color);
}

double Painter::text_width(std::string_view utf8, double size) {
  const Font& face = font();
  double units = 0.0;
  for (std::size_t at = 0; at < utf8.size();) units += face.advance(face.glyph_of(next_character(utf8, at)));
  return units * size / face.units_per_em;
}

bool Painter::write_png(const std::string& path, std::int64_t dpi) const {
  const auto row_bytes = static_cast<std::size_t>(width_) * 3U;
  std::vector<std::uint8_t> filtered;
  filtered.reserve((row_bytes + 1U) * static_cast<std::size_t>(height_));
  for (std::int64_t row = 0; row < height_; ++row) {
    const std::size_t at = static_cast<std::size_t>(row) * row_bytes;
    filtered.push_back(2);  // each byte less the one above it
    for (std::size_t i = 0; i < row_bytes; ++i) {
      const std::uint8_t above = row == 0 ? 0 : rgb_[at - row_bytes + i];
      filtered.push_back(static_cast<std::uint8_t>(rgb_[at + i] - above));
    }
  }
  std::uint32_t low = 1, high = 0;  // the zlib check value
  for (const std::uint8_t byte : filtered) {
    low = (low + byte) % 65521U;
    high = (high + low) % 65521U;
  }
  std::string data = "\x78\x01";
  data += deflate_runs(filtered);
  big_endian(data, high << 16U | low);

  std::string png = "\x89PNG\r\n\x1a\n";
  std::string header;
  big_endian(header, static_cast<std::uint32_t>(width_));
  big_endian(header, static_cast<std::uint32_t>(height_));
  header += std::string("\x08\x02\x00\x00\x00", 5);  // 8 bits, red-green-blue
  chunk(png, "IHDR", header);
  std::string density;
  const auto per_metre = static_cast<std::uint32_t>(std::llround(static_cast<double>(dpi) / 0.0254));
  big_endian(density, per_metre);
  big_endian(density, per_metre);
  density.push_back(1);
  chunk(png, "pHYs", density);
  chunk(png, "IDAT", data);
  chunk(png, "IEND", {});

  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out.write(png.data(), static_cast<std::streamsize>(png.size()));
  return static_cast<bool>(out);
}

}  // namespace pluss::pl::raster
