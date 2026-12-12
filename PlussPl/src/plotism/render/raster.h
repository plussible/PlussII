#pragma once

// Draws filled and outlined paths and lines of text into pixels, and writes them as a PNG. It needs no library and no font of
// the system, so that a figure can be saved as a PNG on any machine.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace pluss::pl::raster {

struct Point {
  double x{0.0};
  double y{0.0};
};

// Components from 0 to 1.
struct Color {
  double red{0.0};
  double green{0.0};
  double blue{0.0};
  double alpha{1.0};
};

using Rings = std::vector<std::vector<Point>>;

// Coordinates are those of the figure (y downwards); the picture is width by height pixels.
class Painter {
 public:
  Painter(std::int64_t width, std::int64_t height, double figure_width, double figure_height, Color background);

  // Until the matching unclip, drawing is cut at this rectangle.
  void clip(double x, double y, double width, double height);
  void unclip();

  void fill(const Rings& rings, Color color);
  // Round joins and ends.
  void stroke(const Rings& lines, bool closed, double width, Color color);
  // `start` is the left end of the baseline before turning. The glyphs are made `x_scale` times as wide, and the whole is
  // turned by `degrees` (clockwise on the page) about `pivot`.
  void text(Point start, std::string_view utf8, double size, double x_scale, Color color, double degrees, Point pivot);

  // How wide the text comes out at this size, in figure units.
  [[nodiscard]] static double text_width(std::string_view utf8, double size);

  // Writes the picture; false when the file cannot be written.
  [[nodiscard]] bool write_png(const std::string& path, std::int64_t dpi) const;

 private:
  struct Box {
    double left, top, right, bottom;
  };
  void fill_pixels_(const Rings& rings, Color color);  // rings already in pixels

  std::int64_t width_{0};
  std::int64_t height_{0};
  double scale_x_{1.0};
  double scale_y_{1.0};
  std::vector<std::uint8_t> rgb_{};
  std::vector<Box> clips_{};
};

}  // namespace pluss::pl::raster
