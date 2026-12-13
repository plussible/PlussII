// The detector of Ice. It lives in the vision library, since it is built from the box operations there.

#include <pluss/ai/ice/models/insight/detector.h>

#include "pluss/ai/interpolate.h"
#include "pluss/tils.h"

#include "CodeM/core/Series.h"
#include "Ice/models/insight/layers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <string>

namespace pluss::ai::ice::models {
namespace {

namespace nn = ::pluss::nn;
namespace ops = ::pluss::ai::insight::ops;
using ::pluss::Series;

// The maps of the pyramid: how many pixels apart their points are, and the largest distance to a side (in pixels) a
// point of each is asked to predict. A map takes the objects the finer ones do not reach.
constexpr std::array<std::int64_t, 5> kStrides = {8, 16, 32, 64, 128};
constexpr std::array<double, 5> kReach = {64, 128, 256, 512, std::numeric_limits<double>::infinity()};
// Only points this many strides from the centre of a box learn it.
constexpr double kCentreRadius = 1.5;
// The score every class starts at, so that the many empty points do not swamp the first steps (Lin et al., 2017).
constexpr double kFirstScore = 0.01;
constexpr double kHeadSpread = 0.01;
constexpr std::int64_t kNormGroups = 32;
// What evaluate() asks of a box: precision over recall needs the unsure detections too.
constexpr double kEvaluationScore = 0.05;

std::int64_t covering(std::int64_t length, std::int64_t stride) { return (length + stride - 1) / stride; }

nn::Conv2d head_conv(std::int64_t in, std::int64_t out, double bias = 0.0) {
  nn::Conv2d layer(in, out, 3, nn::ConvArgs{.padding = 1});
  const ::pluss::DisableGrad no_grad;
  auto& weight = layer->weight();
  weight.copy_(pluss::series::randn(weight.sizes(), weight.scalar_type(), ::pluss::tils::next_rng_seed())
                   .mul(kHeadSpread));
  layer->bias().copy_(pluss::series::full(layer->bias().sizes(), bias, layer->bias().scalar_type()));
  return layer;
}

// Convolutions with group norm, which unlike batch norm does not mind the small batches detection trains with.
class Tower final : public nn::Module {
public:
  Tower(std::int64_t width, int layers) : Module(true) {
    for (int i = 0; i < layers; ++i) {
      convs_.push_back(std::make_unique<nn::Conv2d>(head_conv(width, width)));
      norms_.push_back(std::make_unique<nn::GroupNorm>(
          nn::GroupNormOptions{.groups = std::gcd(kNormGroups, width), .channels = width}));
      module_record("conv" + std::to_string(i), *convs_.back());
      module_record("norm" + std::to_string(i), *norms_.back());
    }
  }

  [[nodiscard]] Series forward(const Series& x) const {
    Series out = x;
    for (std::size_t i = 0; i < convs_.size(); ++i) {
      out = norms_[i]->get()->forward(convs_[i]->get()->forward(out)).relu();
    }
    return out;
  }

private:
  std::vector<std::unique_ptr<nn::Conv2d>> convs_;
  std::vector<std::unique_ptr<nn::GroupNorm>> norms_;
};

// The points of all maps of a picture of this size, one after another.
struct Points {
  Series x, y, stride, lower, upper;  // [points] each
  std::vector<std::int64_t> per_map;
};

Points points_of(std::int64_t height, std::int64_t width, ::pluss::Platform platform) {
  std::vector<Series> at, stride, lower, upper;
  Points out;
  for (std::size_t map = 0; map < kStrides.size(); ++map) {
    const std::int64_t step = kStrides[map];
    const Series here = ops::grid_points(covering(height, step), covering(width, step), static_cast<double>(step),
                                         platform);
    const std::int64_t count = here.size(0);
    const auto filled = [&](double value) {
      return pluss::series::full({count}, value, ::pluss::ScalarType::Float32).to(platform);
    };
    at.push_back(here);
    stride.push_back(filled(static_cast<double>(step)));
    lower.push_back(filled(map == 0 ? 0.0 : kReach[map - 1]));
    upper.push_back(filled(kReach[map]));
    out.per_map.push_back(count);
  }
  const Series all = pluss::series::unite(at, 0);
  out.x = all.select(1, 0);
  out.y = all.select(1, 1);
  out.stride = pluss::series::unite(stride, 0);
  out.lower = pluss::series::unite(lower, 0);
  out.upper = pluss::series::unite(upper, 0);
  return out;
}

// What each point of one picture is to say: the classes [points, classes] (all 0 for background), whether it has a box
// [points] and that box [points, 4].
struct Wanted {
  Series classes, taken, boxes;
};

Wanted wanted_of(const Points& points, const Series& boxes, const Series& labels, std::int64_t classes) {
  const ::pluss::Platform platform = points.x.platform();
  const std::int64_t count = points.x.size(0);
  const auto zeros = [&](std::vector<std::int64_t> shape) {
    return pluss::series::full(shape, 0.0, ::pluss::ScalarType::Float32).to(platform);
  };
  if (boxes.size(0) == 0) return {zeros({count, classes}), zeros({count}), zeros({count, 4})};

  // Every point against every box, [points, objects].
  const Series px = points.x.unsqueeze(1), py = points.y.unsqueeze(1);
  const Series x1 = boxes.select(1, 0).unsqueeze(0), y1 = boxes.select(1, 1).unsqueeze(0);
  const Series x2 = boxes.select(1, 2).unsqueeze(0), y2 = boxes.select(1, 3).unsqueeze(0);
  const Series left = px - x1, top = py - y1, right = x2 - px, bottom = y2 - py;

  const Series inside = left.minimum(top).minimum(right).minimum(bottom).gt(0.0);
  const Series reach = left.maximum(top).maximum(right).maximum(bottom);
  const Series fits = reach.gt(points.lower.unsqueeze(1)).logical_and(reach.le(points.upper.unsqueeze(1)));
  const Series off = (px - (x1 + x2) * 0.5).abs().maximum((py - (y1 + y2) * 0.5).abs());
  const Series central = off.lt(points.stride.unsqueeze(1) * kCentreRadius);
  const Series allowed = inside.logical_and(fits).logical_and(central);

  // Of the boxes a point may learn, the smallest.
  const Series area = left * 0.0 + (x2 - x1) * (y2 - y1);
  const Series never = pluss::series::full({}, std::numeric_limits<double>::infinity(), area.scalar_type()).to(platform);
  const Series chosen = pluss::series::where(allowed, area, never).argmin(1);
  const Series taken = allowed.to(::pluss::ScalarType::Float32).amax(1, false);

  const Series kinds = pluss::series::arange(0, static_cast<double>(classes), 1)
                           .to(::pluss::ScalarType::Int64)
                           .to(platform);
  const Series of_point = labels.index_select(0, chosen);
  const Series one_hot =
      kinds.unsqueeze(0).eq(of_point.unsqueeze(1)).to(::pluss::ScalarType::Float32) * taken.unsqueeze(1);
  return {one_hot, taken, boxes.index_select(0, chosen)};
}

// Boxes from points and the distances to their sides, [..., points, 4].
Series boxes_at(const Points& points, const Series& distances) {
  const std::int64_t last = distances.dim() - 1;
  return pluss::series::pile(std::vector<Series>{points.x - distances.select(last, 0),
                                                 points.y - distances.select(last, 1),
                                                 points.x + distances.select(last, 2),
                                                 points.y + distances.select(last, 3)},
                             -1);
}

}  // namespace

struct Detector::Head final : nn::Module {
  Head(const DetectorOptions& options, const std::vector<std::int64_t>& feature_channels)
      : Module(true),
        class_tower(options.width, options.head_layers),
        box_tower(options.width, options.head_layers),
        p6(he_conv(options.width, options.width, 3, 2)),
        p7(he_conv(options.width, options.width, 3, 2)),
        classes(head_conv(options.width, options.classes, -std::log((1.0 - kFirstScore) / kFirstScore))),
        distances(head_conv(options.width, 4, 1.0)),  // start with boxes about two strides across, not empty ones
        centre(head_conv(options.width, 1)) {
    for (std::size_t i = 0; i < feature_channels.size(); ++i) {
      lateral.push_back(std::make_unique<nn::Conv2d>(feature_channels[i], options.width, 1));
      smooth.push_back(std::make_unique<nn::Conv2d>(options.width, options.width, 3, nn::ConvArgs{.padding = 1}));
      module_record("lateral" + std::to_string(i), *lateral.back());
      module_record("smooth" + std::to_string(i), *smooth.back());
    }
    module_record("p6", p6);
    module_record("p7", p7);
    module_record("class_tower", class_tower);
    module_record("box_tower", box_tower);
    module_record("classes", classes);
    module_record("distances", distances);
    module_record("centre", centre);
  }

  // The backbone's three maps to the five of the pyramid: each finer one also gets what the coarser ones saw.
  [[nodiscard]] std::vector<Series> pyramid(const std::vector<Series>& features) const {
    std::vector<Series> out(features.size(), pluss::series::undefined());
    Series above = pluss::series::undefined();
    for (std::size_t i = features.size(); i-- > 0;) {
      Series here = lateral[i]->get()->forward(features[i]);
      if (above.defined()) here = here + pluss::ai::interpolate(above, {here.size(2), here.size(3)});
      above = here;
      out[i] = smooth[i]->get()->forward(here);
    }
    out.push_back(p6->forward(out.back()));
    out.push_back(p7->forward(out.back().relu()));
    return out;
  }

  Tower class_tower, box_tower;
  nn::Conv2d p6, p7, classes, distances, centre;
  std::vector<std::unique_ptr<nn::Conv2d>> lateral, smooth;
};

Detector::Detector(DetectorOptions options)
    : options_(std::move(options)),
      backbone_({.depth = options_.depth, .classes = 0, .channels = options_.channels}) {
  PLUSS_CHECK(options_.classes > 0 && options_.width > 0 && options_.head_layers >= 0,
              "pluss::ai::ice::models::Detector: classes and width must be positive");
  if (options_.mean.empty() && options_.deviation.empty()) {
    const bool colour = options_.channels == 3;
    const auto channels = static_cast<std::size_t>(options_.channels);
    options_.mean = colour ? std::vector<double>{0.485, 0.456, 0.406} : std::vector<double>(channels, 0.5);
    options_.deviation = colour ? std::vector<double>{0.229, 0.224, 0.225} : std::vector<double>(channels, 0.25);
  }
  PLUSS_CHECK(static_cast<std::int64_t>(options_.mean.size()) == options_.channels &&
                  static_cast<std::int64_t>(options_.deviation.size()) == options_.channels,
              "pluss::ai::ice::models::Detector: mean and deviation take one value per channel");
  head_ = std::make_shared<Head>(options_, backbone_.channels());
  register_module(backbone_.module());
  register_module(*head_);
}

Series Detector::forward(const Series& x) const {
  PLUSS_CALL_GUARD();
  PLUSS_CHECK(x.dim() == 4 && x.size(1) == options_.channels,
              "pluss::ai::ice::models::Detector: expected pictures [N, " + std::to_string(options_.channels) +
                  ", height, width]");
  const auto per_channel = [&](const std::vector<double>& values) {
    return pluss::series::make(values)
        .to(x.scalar_type())
        .reshape({1, options_.channels, 1, 1})
        .to(x.platform());
  };
  const auto& head = static_cast<const Head&>(*head_);
  const Series normal = (x - per_channel(options_.mean)) / per_channel(options_.deviation);
  const auto maps = head.pyramid(backbone_.features(normal));

  std::vector<Series> out;
  for (std::size_t map = 0; map < maps.size(); ++map) {
    const Series seen = head.box_tower.forward(maps[map]);
    const Series parts = pluss::series::unite(
        std::vector<Series>{head.classes->forward(head.class_tower.forward(maps[map])),
                            head.distances->forward(seen).relu() * static_cast<double>(kStrides[map]),
                            head.centre->forward(seen)},
        1);
    out.push_back(parts.flatten(2, 3).transpose(1, 2));  // [N, points of this map, classes + 5]
  }
  return pluss::series::unite(out, 1);
}

Series Detector::compute_loss(const Series& predictions, const Batch& batch, const StepContext& ctx) const {
  PLUSS_CALL_GUARD();
  PLUSS_CHECK(batch.has_targets() && batch.has(batch_field_names::extra(2)),
              "pluss::ai::ice::models::Detector: a batch needs pictures, objects and their numbers, as a "
              "insight::DetectionSet gives them");
  const std::int64_t pictures = batch.inputs().size(0);
  const std::int64_t kinds = options_.classes;
  const Points points = points_of(batch.inputs().size(2), batch.inputs().size(3), predictions.platform());
  const std::int64_t count = points.x.size(0);

  std::vector<Series> classes, taken, boxes;
  for (const ops::Objects& own :
       ::pluss::ai::insight::split_objects(batch.targets(), batch.field(batch_field_names::extra(2)))) {
    if (own.labels.size(0) > 0) {
      PLUSS_CHECK(own.labels.max().to(::pluss::pCPU).item<std::int64_t>() < kinds,
                  "pluss::ai::ice::models::Detector: the data has more classes than the detector was built for");
    }
    const Wanted wanted = wanted_of(points, own.boxes, own.labels, kinds);
    classes.push_back(wanted.classes);
    taken.push_back(wanted.taken);
    boxes.push_back(wanted.boxes);
  }
  PLUSS_CHECK(static_cast<std::int64_t>(classes.size()) == pictures,
              "pluss::ai::ice::models::Detector: one object count per picture");

  const Series flat = predictions.reshape({pictures * count, kinds + 5});
  const Series target_classes = pluss::series::unite(classes, 0);
  const Series has_box = pluss::series::unite(taken, 0);
  const Series target_boxes = pluss::series::unite(boxes, 0);
  const double found = std::max(1.0, has_box.sum().to(::pluss::pCPU).item<double>());

  const Series class_loss = nn::losses::SigmoidFocal(flat.slice(1, 0, kinds), target_classes,
                                                     {.reduction = nn::LossReduction::Sum});

  // The boxes and centre scores count only where a point has a box.
  const Series distances = flat.slice(1, kinds, kinds + 4).reshape({pictures, count, 4});
  const Series predicted = boxes_at(points, distances).reshape({pictures * count, 4});
  const Series box_loss = (ops::box_loss(predicted, target_boxes, ops::Overlap::Generalized) * has_box).sum();

  const auto side = [&](std::int64_t which, const Series& at, double sign) {
    const Series to_side = (at.unsqueeze(0) - target_boxes.select(1, which).reshape({pictures, count})) * sign;
    const Series flat_side = to_side.reshape({pictures * count});
    return pluss::series::where(has_box.gt(0.0), flat_side, flat_side * 0.0 + 1.0);
  };
  const Series left = side(0, points.x, 1.0), top = side(1, points.y, 1.0);
  const Series right = side(2, points.x, -1.0), bottom = side(3, points.y, -1.0);
  const Series central =
      (left.minimum(right) / left.maximum(right) * (top.minimum(bottom) / top.maximum(bottom))).sqrt();
  const Series centre_loss =
      (nn::losses::BCEWithLogits(flat.select(1, kinds + 4), central, {.reduction = nn::LossReduction::None}) *
       has_box)
          .sum();

  return apply_objective_regularization_((class_loss + box_loss + centre_loss) / found, ctx);
}

StepResult Detector::test_step(const Batch&, const StepContext&) const {
  PLUSS_FAIL("pluss::ai::ice::models::Detector: use evaluate(data), which gives the mean average precision");
}

std::vector<ops::Objects> Detector::detect(const Series& pictures, const DetectOptions& options) const {
  PLUSS_CALL_GUARD();
  PLUSS_CHECK(options.most > 0 && options.candidates > 0,
              "pluss::ai::ice::models::Detector::detect: most and candidates must be positive");
  const ::pluss::DisableGrad no_grad;
  const Series all = infer(pictures).detach();
  const std::int64_t height = pictures.size(2), width = pictures.size(3), kinds = options_.classes;
  const Points points = points_of(height, width, all.platform());

  std::vector<ops::Objects> out;
  for (std::int64_t picture = 0; picture < all.size(0); ++picture) {
    const Series own = all.select(0, picture);
    const Series scores =
        (own.slice(1, 0, kinds).sigmoid() * own.select(1, kinds + 4).sigmoid().unsqueeze(1)).sqrt();
    const Series boxes = boxes_at(points, own.slice(1, kinds, kinds + 4).contiguous());

    std::vector<Series> kept_boxes, kept_scores, kept_labels;
    std::int64_t first = 0;
    for (const std::int64_t count : points.per_map) {
      const Series here = scores.slice(0, first, first + count).contiguous();
      const Series above = here.gt(options.score).nonzero();  // [found, 2]: which point, which class
      const std::int64_t found = above.defined() && above.dim() == 2 ? above.size(0) : 0;
      if (found > 0) {
        Series point = above.select(1, 0).contiguous();
        Series label = above.select(1, 1).contiguous();
        Series score = here.reshape({count * kinds}).index_select(0, point * kinds + label);
        if (found > options.candidates) {
          const Series best = score.topk_pair(options.candidates, 0).second;
          point = point.index_select(0, best);
          label = label.index_select(0, best);
          score = score.index_select(0, best);
        }
        kept_boxes.push_back(boxes.index_select(0, point + first));
        kept_labels.push_back(label);
        kept_scores.push_back(score);
      }
      first += count;
    }

    if (kept_boxes.empty()) {
      out.push_back({pluss::series::empty({0, 4}, ::pluss::ScalarType::Float32),
                     pluss::series::empty({0}, ::pluss::ScalarType::Int64),
                     pluss::series::empty({0}, ::pluss::ScalarType::Float32)});
      continue;
    }
    const Series found = ops::clip_boxes(pluss::series::unite(kept_boxes, 0), height, width);
    const Series labels = pluss::series::unite(kept_labels, 0);
    const Series values = pluss::series::unite(kept_scores, 0);
    Series keep = ops::batched_nms(found, values, labels, options.overlap);
    if (keep.size(0) > options.most) keep = keep.slice(0, 0, options.most);
    out.push_back({found.index_select(0, keep).to(::pluss::pCPU), labels.index_select(0, keep).to(::pluss::pCPU),
                   values.index_select(0, keep).to(::pluss::pCPU)});
  }
  return out;
}

::pluss::ai::insight::DetectionMetric::Result Detector::evaluate(const ::pluss::ai::insight::DetectionSet& data,
                                                               std::int64_t batch_size) const {
  PLUSS_CALL_GUARD();
  ::pluss::ai::insight::DetectionMetric metric;
  ::pluss::loader::DataLoader batches(data, {.batch_size = batch_size});
  for (const auto& batch : batches) {
    const auto found = detect(batch.x(), {.score = kEvaluationScore});
    const auto truth = ::pluss::ai::insight::split_objects(batch[1], batch[2]);
    for (std::size_t i = 0; i < found.size(); ++i) metric.add(found[i], truth[i]);
  }
  return metric.compute();
}

}  // namespace pluss::ai::ice::models
