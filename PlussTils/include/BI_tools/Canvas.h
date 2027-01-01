#pragma once
#include <BI_tools/EditorPolicy.h>
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <vector>

// The geometry of a canvas page: rectangles on a fixed canvas that never overlap. Every position and size is a whole number of
// thousandths of the canvas (or of the section that holds it) along each axis, so a page keeps its shape at any screen size and
// saves without rounding.
namespace pluss::bi::editor::canvas {

struct Rect {
  long x = 0, y = 0, w = 0, h = 0;
  [[nodiscard]] long right() const { return x + w; }
  [[nodiscard]] long bottom() const { return y + h; }
  bool operator==(const Rect&) const = default;
};

inline constexpr long whole = EditorPolicy::canvas_extent;   // the canvas, in thousandths, along each axis

inline bool overlaps(const Rect& a, const Rect& b) { return a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom(); }
inline bool inside(const Rect& r, const Rect& bounds) { return r.w > 0 && r.h > 0 && r.x >= bounds.x && r.y >= bounds.y && r.right() <= bounds.right() && r.bottom() <= bounds.bottom(); }

// True when `r` lies inside `bounds` and covers none of `others` (the one at `skip`, if any, is ignored: it is the item being moved).
inline bool fits(const std::vector<Rect>& others, const Rect& r, const Rect& bounds, std::optional<std::size_t> skip = std::nullopt) {
  if (!inside(r, bounds)) return false;
  for (std::size_t i = 0; i < others.size(); ++i)
    if ((!skip || *skip != i) && overlaps(others[i], r)) return false;
  return true;
}

// Where an item dropped at (x, y) lands. The item keeps its own size, anchored with its top-left corner at the point; it is clipped to
// the free space around the point (so it fills the gap when the gap is smaller), then each edge within `snap` of a neighbour or of the
// bounds moves onto it. Returns nothing when the point lies on another item or outside the bounds, or the gap is under `least` on a side.
inline std::optional<Rect> drop(const std::vector<Rect>& others, const Rect& bounds, long x, long y, long w, long h,
                                std::optional<std::size_t> skip = std::nullopt,
                                long snap = EditorPolicy::canvas_snap, long least = EditorPolicy::canvas_least) {
  if (x < bounds.x || y < bounds.y || x >= bounds.right() || y >= bounds.bottom()) return std::nullopt;
  for (std::size_t i = 0; i < others.size(); ++i)
    if ((!skip || *skip != i) && x >= others[i].x && x < others[i].right() && y >= others[i].y && y < others[i].bottom()) return std::nullopt;
  // The top-left corner snaps first: onto a neighbour's right or bottom edge, or onto the bounds, when one is within `snap` before the point.
  for (const Rect& o : others) {
    if (o.right() <= x && x - o.right() <= snap) x = o.right();
    if (o.bottom() <= y && y - o.bottom() <= snap) y = o.bottom();
  }
  if (x - bounds.x <= snap) x = bounds.x;
  if (y - bounds.y <= snap) y = bounds.y;
  Rect r{x, y, std::min(w, bounds.right() - x), std::min(h, bounds.bottom() - y)};
  // Clip against every other item that the rectangle would cover: shrink the side that loses the least.
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t i = 0; i < others.size(); ++i) {
      if ((skip && *skip == i) || !overlaps(others[i], r)) continue;
      const Rect& o = others[i];
      const long by_width = o.x > r.x ? o.x - r.x : 0, by_height = o.y > r.y ? o.y - r.y : 0;   // what remains if only that axis is cut
      if (by_width >= by_height && by_width > 0) r.w = by_width;
      else if (by_height > 0) r.h = by_height;
      else return std::nullopt;
      changed = true;
    }
  }
  if (r.w < least || r.h < least) return std::nullopt;
  // Edges within `snap` of a neighbour's facing edge, or of the bounds, move onto it, as long as nothing is then covered.
  const auto grow = [&](Rect next) { return fits(others, next, bounds, skip) ? next : r; };
  Rect with = r;
  with.w = r.w;
  long best = snap + 1;
  for (const Rect& o : others) {   // the right edge to a left edge, or to the same right edge
    for (const long edge : {o.x, o.right()}) if (std::labs(edge - r.right()) < best && edge > r.x) { best = std::labs(edge - r.right()); with.w = edge - r.x; }
  }
  if (std::labs(bounds.right() - r.right()) < best) with.w = bounds.right() - r.x;
  r = grow(with);
  with = r;
  best = snap + 1;
  for (const Rect& o : others) for (const long edge : {o.y, o.bottom()}) if (std::labs(edge - r.bottom()) < best && edge > r.y) { best = std::labs(edge - r.bottom()); with.h = edge - r.y; }
  if (std::labs(bounds.bottom() - r.bottom()) < best) with.h = bounds.bottom() - r.y;
  r = grow(with);
  return r;
}

// Which side of an item is being dragged.
enum class Edge { Left, Right, Top, Bottom };

// Moves one edge of item `index` to `to`. The item takes free space first; a neighbour in the way gives up the width or height the item
// gains, down to `least`, and the edge stops there when a neighbour can give no more. Neighbours move only on the edge facing the item.
// Returns the rectangles after the change; the edge is clamped to the bounds and to the room available.
inline std::vector<Rect> drag_edge(std::vector<Rect> items, std::size_t index, Edge edge, long to, const Rect& bounds,
                                   long least = EditorPolicy::canvas_least) {
  Rect& self = items.at(index);
  const bool horizontal = edge == Edge::Left || edge == Edge::Right;
  const bool outward = edge == Edge::Right || edge == Edge::Bottom;   // the edge moves to larger coordinates when it grows
  const long fixed_side = horizontal ? (outward ? self.x : self.right()) : (outward ? self.y : self.bottom());
  long target = std::clamp(to, horizontal ? bounds.x : bounds.y, horizontal ? bounds.right() : bounds.bottom());
  // Not past the opposite side of the item itself, which keeps `least` of it.
  target = outward ? std::max(target, fixed_side + least) : std::min(target, fixed_side - least);
  const long current = horizontal ? (outward ? self.right() : self.x) : (outward ? self.bottom() : self.y);
  const bool growing = outward ? target > current : target < current;
  if (growing) {
    // How far the edge can go: each neighbour in the way can shrink to `least`, and the neighbours beyond keep their place.
    long reach = target;
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (i == index) continue;
      const Rect& o = items[i];
      const bool across = horizontal ? (o.y < self.bottom() && self.y < o.bottom()) : (o.x < self.right() && self.x < o.right());
      if (!across) continue;
      if (horizontal) {
        if (outward && o.x >= self.right()) reach = std::min(reach, o.right() - least);
        if (!outward && o.right() <= self.x) reach = std::max(reach, o.x + least);
      } else {
        if (outward && o.y >= self.bottom()) reach = std::min(reach, o.bottom() - least);
        if (!outward && o.bottom() <= self.y) reach = std::max(reach, o.y + least);
      }
    }
    target = reach;
  }
  Rect next = self;
  if (horizontal) { if (outward) next.w = target - self.x; else { next.w = self.right() - target; next.x = target; } }
  else { if (outward) next.h = target - self.y; else { next.h = self.bottom() - target; next.y = target; } }
  if (next.w < least || next.h < least) return items;
  // Neighbours in the way lose what the item took; the others are not touched.
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i == index || !overlaps(items[i], next)) continue;
    Rect& o = items[i];
    if (horizontal) { if (outward) { o.w = o.right() - next.right(); o.x = next.right(); } else o.w = next.x - o.x; }
    else { if (outward) { o.h = o.bottom() - next.bottom(); o.y = next.bottom(); } else o.h = next.y - o.y; }
  }
  self = next;
  return items;
}

// `count` equal rectangles that fill a box whose width is `shape` times its height (as drawn, in pixels): as many columns as suit that shape
// (side by side when it is wide and short, stacked when it is tall), then rows, each rectangle the same size to the thousandth. A section's
// cards and a card's pockets are laid out by this one rule.
inline std::vector<Rect> equal(std::size_t count, double shape) {
  std::vector<Rect> cells;
  if (!count) return cells;
  const auto columns = std::clamp<std::size_t>(static_cast<std::size_t>(std::lround(std::sqrt(static_cast<double>(count) * std::max(shape, 1e-6)))), 1, count);
  const std::size_t rows = (count + columns - 1) / columns;
  const auto edge = [](std::size_t i, std::size_t parts) { return static_cast<long>(i * static_cast<std::size_t>(whole) / parts); };
  for (std::size_t i = 0; i < count; ++i) {
    const std::size_t column = i % columns, row = i / columns;
    cells.push_back({edge(column, columns), edge(row, rows), edge(column + 1, columns) - edge(column, columns), edge(row + 1, rows) - edge(row, rows)});
  }
  return cells;
}

}  // namespace pluss::bi::editor::canvas
