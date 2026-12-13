#pragma once

// Drawing on images. Every shape is a set of pixels, and paint() colours any set, so a shape that is not offered here
// is a Bool mask away. The rest (polygons, lines, ellipses, boxes, text, segmentation masks, grids) are built on it.
//
// Images are [channels, height, width], on any device, and a new image is returned. Coordinates are in pixels: x to the
// right and y down from the top left corner, so the first pixel covers 0..1 both ways and a pixel belongs to a shape
// when its centre is inside it.

#include <pluss/core.h>

#include <cstdint>
#include <string>
#include <vector>

namespace pluss::ai::insight::draw {

struct Point {
  double x = 0;
  double y = 0;
};

struct Style {
  // One value for all channels or one per channel, in the image's own range (0..255 for UInt8, 0..1 for floats).
  // Empty means white.
  std::vector<double> color;
  double width = 0;      // 0 fills the shape; a positive width draws its outline that thick
  double opacity = 1.0;  // 1 covers what is underneath
};

// Colours the pixels where `mask` ([height, width], Bool) is true. Style's width does not apply.
::pluss::Series paint(const ::pluss::Series& image, const ::pluss::Series& mask, const Style& style = {});

// The closed shape through `points`, in order. Any number of corners; it may be concave or cross itself (a point is
// inside when a ray from it crosses the outline an odd number of times).
::pluss::Series polygon(const ::pluss::Series& image, const std::vector<Point>& points, const Style& style = {});

// The path through `points`, left open. A width of 0 means 1.
::pluss::Series line(const ::pluss::Series& image, const std::vector<Point>& points, const Style& style = {});

// Radii along x and y; equal radii give a circle.
::pluss::Series ellipse(const ::pluss::Series& image, Point centre, double radius_x, double radius_y,
                        const Style& style = {});

// Boxes [N, 4] as left, top, right, bottom, the form detectors use. The outline lies inside the box.
::pluss::Series boxes(const ::pluss::Series& image, const ::pluss::Series& boxes, const Style& style = {.width = 2});

// Words in the built-in letters, `at` being the top left corner of the first. A letter is 5 x 8 pixels at scale 1, with a
// pixel between letters; "\n" starts a new line. Printable ASCII is covered, and anything else shows as "?".
// Style's width does not apply.
::pluss::Series text(const ::pluss::Series& image, const std::string& words, Point at, const Style& style = {},
                     std::int64_t scale = 1);

// The pixels text() would take for these words: width and height.
Point text_size(const std::string& words, std::int64_t scale = 1);

// boxes() with a name on each: a filled tag of the box's colour above it (inside it at the top of the picture), with the
// name in black or white, whichever reads better.
::pluss::Series labelled_boxes(const ::pluss::Series& image, const ::pluss::Series& boxes,
                               const std::vector<std::string>& names, const Style& style = {.width = 2},
                               std::int64_t scale = 1);

// One colour per mask of [N, height, width] (Bool): segmentation results over the picture. Without colours, a fixed set
// of distinct ones is used.
::pluss::Series masks(const ::pluss::Series& image, const ::pluss::Series& masks, double opacity = 0.6,
                      const std::vector<std::vector<double>>& colors = {});

// Pictures [N, channels, height, width] side by side, `columns` to a row, with `padding` pixels of `fill` around each.
::pluss::Series grid(const ::pluss::Series& images, std::int64_t columns = 8, std::int64_t padding = 2,
                     double fill = 0);

}  // namespace pluss::ai::insight::draw
