// Box geometry, anchors and matching. All of it is written with Series operations, so one code serves every device and
// gradients follow.

#include <pluss/ai/insight/ops.h>

#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace pluss::ai::insight::ops {
namespace {

using ::pluss::ScalarType;
using ::pluss::Series;

// The guard against dividing by zero, and the largest change of log size a predicted
// offset may ask for.
constexpr double kTiny = 1e-7;
const double kMostLogGrowth = std::log(1000.0 / 16.0);

void check_boxes(const Series& boxes, const char* op) {
  PLUSS_CHECK(boxes.defined() && boxes.dim() == 2 && boxes.size(1) == 4,
              std::string("insight::ops::") + op + ": expected boxes shaped [N, 4]");
}

struct Corners {
  Series x1, y1, x2, y2;
};

Corners corners(const Series& boxes) {
  const std::int64_t last = boxes.dim() - 1;
  return {boxes.select(last, 0), boxes.select(last, 1), boxes.select(last, 2), boxes.select(last, 3)};
}

Series stack4(const Series& a, const Series& b, const Series& c, const Series& d) {
  return ::pluss::series::pile(std::vector<Series>{a, b, c, d}, -1);
}

Series floating(const Series& boxes) {
  return boxes.is_floating_point() ? boxes : boxes.to(ScalarType::Float32);
}

Series area_of(const Corners& box) { return (box.x2 - box.x1) * (box.y2 - box.y1); }

// The overlap of boxes whose leading dimensions broadcast against each other. `union_guard` and `outer_guard` are what
// the losses add under their divisions; the pairwise forms add nothing there.
Series overlap(const Series& a, const Series& b, Overlap kind, double union_guard, double outer_guard) {
  const Corners p = corners(a), t = corners(b);
  const Series wide = (p.x2.minimum(t.x2) - p.x1.maximum(t.x1)).clamp_min(0.0);
  const Series high = (p.y2.minimum(t.y2) - p.y1.maximum(t.y1)).clamp_min(0.0);
  const Series both = wide * high;
  const Series either = area_of(p) + area_of(t) - both;
  const Series iou = both / (either + union_guard);
  if (kind == Overlap::Plain) return iou;

  const Series outer_wide = (p.x2.maximum(t.x2) - p.x1.minimum(t.x1)).clamp_min(0.0);
  const Series outer_high = (p.y2.maximum(t.y2) - p.y1.minimum(t.y1)).clamp_min(0.0);
  if (kind == Overlap::Generalized) {
    const Series outer = outer_wide * outer_high;
    return iou - (outer - either) / (outer + outer_guard);
  }
  const Series diagonal = outer_wide.square() + outer_high.square() + kTiny;
  const Series apart = ((p.x1 + p.x2 - t.x1 - t.x2) * 0.5).square() + ((p.y1 + p.y2 - t.y1 - t.y2) * 0.5).square();
  const Series distance = iou - apart / diagonal;
  if (kind == Overlap::Distance) return distance;

  const Series turn = ((p.x2 - p.x1) / (p.y2 - p.y1)).atan() - ((t.x2 - t.x1) / (t.y2 - t.y1)).atan();
  const Series shape = turn.square() * (4.0 / (std::numbers::pi * std::numbers::pi));
  // The weight of the shape term is a weight, not something to learn from.
  const Series weight = (shape / ((shape - iou + 1.0) + kTiny)).detach();
  return distance - weight * shape;
}

}  // namespace

Series box_convert(const Series& boxes, BoxFormat from, BoxFormat to) {
  PLUSS_CHECK(boxes.defined() && boxes.dim() >= 1 && boxes.size(boxes.dim() - 1) == 4,
              "insight::ops::box_convert: the last dimension holds four values");
  if (from == to) return boxes;
  const Corners in = corners(boxes);
  Corners xyxy = in;
  if (from == BoxFormat::Xywh) xyxy = {in.x1, in.y1, in.x1 + in.x2, in.y1 + in.y2};
  if (from == BoxFormat::Cxcywh) {
    const Series half_w = in.x2 * 0.5, half_h = in.y2 * 0.5;
    xyxy = {in.x1 - half_w, in.y1 - half_h, in.x1 + half_w, in.y1 + half_h};
  }
  const Series w = xyxy.x2 - xyxy.x1, h = xyxy.y2 - xyxy.y1;
  if (to == BoxFormat::Xywh) return stack4(xyxy.x1, xyxy.y1, w, h);
  if (to == BoxFormat::Cxcywh) return stack4(xyxy.x1 + w * 0.5, xyxy.y1 + h * 0.5, w, h);
  return stack4(xyxy.x1, xyxy.y1, xyxy.x2, xyxy.y2);
}

Series box_area(const Series& boxes) {
  check_boxes(boxes, "box_area");
  return area_of(corners(floating(boxes)));
}

Series box_iou(const Series& a, const Series& b, Overlap kind) {
  check_boxes(a, "box_iou");
  check_boxes(b, "box_iou");
  return overlap(floating(a).unsqueeze(1), floating(b).unsqueeze(0), kind, 0.0, 0.0);
}

Series box_loss(const Series& predicted, const Series& target, Overlap kind) {
  check_boxes(predicted, "box_loss");
  check_boxes(target, "box_loss");
  PLUSS_CHECK(predicted.size(0) == target.size(0), "insight::ops::box_loss: one target for each predicted box");
  return overlap(floating(predicted), floating(target), kind, kTiny, kTiny) * -1.0 + 1.0;
}

Series clip_boxes(const Series& boxes, std::int64_t height, std::int64_t width) {
  check_boxes(boxes, "clip_boxes");
  PLUSS_CHECK(height > 0 && width > 0, "insight::ops::clip_boxes: the picture's size must be positive");
  const Corners b = corners(boxes);
  const auto across = static_cast<double>(width), down = static_cast<double>(height);
  return stack4(b.x1.clamp(0.0, across), b.y1.clamp(0.0, down), b.x2.clamp(0.0, across), b.y2.clamp(0.0, down));
}

Series keep_large(const Series& boxes, double min_size) {
  check_boxes(boxes, "keep_large");
  const Corners b = corners(boxes);
  return (b.x2 - b.x1).ge(min_size).logical_and((b.y2 - b.y1).ge(min_size)).nonzero().reshape({-1});
}

Series mask_boxes(const Series& masks) {
  PLUSS_CHECK(masks.defined() && masks.dim() == 3, "insight::ops::mask_boxes: expected masks [N, height, width]");
  const std::int64_t height = masks.size(1), width = masks.size(2);
  if (masks.size(0) == 0) {
    return ::pluss::codem::factory::zeros({0, 4}, ScalarType::Float32).to(masks.platform());
  }
  const Series set = masks.ne(0);
  // Along one axis: the first and last positions that hold a set pixel.
  const auto reach = [&](std::int64_t over, std::int64_t length) {
    const Series any = set.to(ScalarType::Float32).amax(over);  // [N, length]
    const Series at = ::pluss::series::arange(0, static_cast<double>(length), 1)
                          .to(ScalarType::Float32)
                          .to(masks.platform());
    const Series first = (at * any + (any * -1.0 + 1.0) * static_cast<double>(length)).amin(1);
    const Series last = (at * any).amax(1);
    return std::pair<Series, Series>{first, last};
  };
  const auto [left, right] = reach(1, width);
  const auto [top, bottom] = reach(2, height);
  const Series filled = set.to(ScalarType::Float32).amax(1).amax(1);
  return stack4(left * filled, top * filled, right * filled, bottom * filled);
}

Series grid_points(std::int64_t rows, std::int64_t columns, double stride, ::pluss::Platform platform) {
  PLUSS_CHECK(rows > 0 && columns > 0 && stride > 0, "insight::ops::grid_points: sizes and stride must be positive");
  const Series cell = ::pluss::series::arange(0, static_cast<double>(rows * columns), 1)
                          .to(ScalarType::Int64)
                          .to(platform);
  const Series x = (cell.remainder(columns).to(ScalarType::Float32) + 0.5) * stride;
  const Series y = (cell.floor_divide(columns).to(ScalarType::Float32) + 0.5) * stride;
  return ::pluss::series::pile(std::vector<Series>{x, y}, 1);
}

Series grid_anchors(std::int64_t rows, std::int64_t columns, double stride, const std::vector<double>& sizes,
                    const std::vector<double>& ratios, ::pluss::Platform platform) {
  PLUSS_CHECK(!sizes.empty() && !ratios.empty(), "insight::ops::grid_anchors: give at least one size and one ratio");
  std::vector<float> shapes;
  for (const double ratio : ratios) {
    PLUSS_CHECK(ratio > 0, "insight::ops::grid_anchors: ratios must be positive");
    for (const double size : sizes) {
      const auto half_w = static_cast<float>(std::nearbyint(size / std::sqrt(ratio) / 2.0));
      const auto half_h = static_cast<float>(std::nearbyint(size * std::sqrt(ratio) / 2.0));
      shapes.insert(shapes.end(), {-half_w, -half_h, half_w, half_h});
    }
  }
  const auto kinds = static_cast<std::int64_t>(shapes.size() / 4);
  const Series base = ::pluss::make_series(shapes, {kinds, 4}).to(platform);
  // Anchors sit on the cells' top left corners.
  const Series corner = grid_points(rows, columns, stride, platform) - 0.5 * stride;
  const Series shift = corner.unite({corner}, 1).unsqueeze(1);  // [cells, 1, 4]
  return (shift + base.unsqueeze(0)).reshape({rows * columns * kinds, 4});
}

Series encode_boxes(const Series& boxes, const Series& anchors, std::array<double, 4> weights) {
  check_boxes(boxes, "encode_boxes");
  check_boxes(anchors, "encode_boxes");
  PLUSS_CHECK(boxes.size(0) == anchors.size(0), "insight::ops::encode_boxes: one anchor for each box");
  const Series box = box_convert(floating(boxes), BoxFormat::Xyxy, BoxFormat::Cxcywh);
  const Series anchor = box_convert(floating(anchors), BoxFormat::Xyxy, BoxFormat::Cxcywh);
  const Corners b = corners(box), a = corners(anchor);  // centre x, centre y, width, height
  return stack4((b.x1 - a.x1) / a.x2 * weights[0], (b.y1 - a.y1) / a.y2 * weights[1], (b.x2 / a.x2).log() * weights[2],
                (b.y2 / a.y2).log() * weights[3]);
}

Series decode_boxes(const Series& offsets, const Series& anchors, std::array<double, 4> weights) {
  check_boxes(offsets, "decode_boxes");
  check_boxes(anchors, "decode_boxes");
  PLUSS_CHECK(offsets.size(0) == anchors.size(0), "insight::ops::decode_boxes: one anchor for each set of offsets");
  const Corners d = corners(offsets);
  const Corners a = corners(box_convert(floating(anchors), BoxFormat::Xyxy, BoxFormat::Cxcywh));
  const Series x = d.x1 / weights[0] * a.x2 + a.x1;
  const Series y = d.y1 / weights[1] * a.y2 + a.y1;
  const Series w = (d.x2 / weights[2]).clamp_max(kMostLogGrowth).exp() * a.x2;
  const Series h = (d.y2 / weights[3]).clamp_max(kMostLogGrowth).exp() * a.y2;
  return stack4(x - w * 0.5, y - h * 0.5, x + w * 0.5, y + h * 0.5);
}

Series match_boxes(const Series& overlaps, double high, double low, bool keep_best) {
  PLUSS_CHECK(overlaps.defined() && overlaps.dim() == 2, "insight::ops::match_boxes: expected [targets, anchors]");
  PLUSS_CHECK(low <= high, "insight::ops::match_boxes: low must not exceed high");
  const std::int64_t anchors = overlaps.size(1);
  const auto filled = [&](std::int64_t value) {
    return ::pluss::codem::factory::zeros({anchors}, ScalarType::Int64).to(overlaps.platform()) + value;
  };
  if (overlaps.size(0) == 0) return filled(-1);
  const Series best = overlaps.amax(0);
  const Series target = overlaps.argmax(0);
  Series out = ::pluss::series::where(best.lt(high), filled(-2), target);
  out = ::pluss::series::where(best.lt(low), filled(-1), out);
  if (keep_best) {
    // Anchors that overlap some target as much as any anchor does keep their own best target.
    const Series wanted = overlaps.eq(overlaps.amax(1).unsqueeze(1)).to(ScalarType::Float32).amax(0).gt(0.0);
    out = ::pluss::series::where(wanted, target, out);
  }
  return out;
}

}  // namespace pluss::ai::insight::ops
