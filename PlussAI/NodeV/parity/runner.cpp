// The NodeV operations run_parity.py and benchmark.py compare with torchvision.

#include <pluss/ai/insight.h>
#include <pluss/nn.h>

#include "tools/parity/runner.h"

#include <optional>

namespace {

namespace insight = pluss::ai::insight;
using parity::integer;
using parity::numbers;
using parity::pair_of;
using parity::Settings;

pluss::ai::InterpolationMode interpolation(const std::string& name) {
  using Mode = pluss::ai::InterpolationMode;
  if (name == "nearest") return Mode::Nearest;
  if (name == "nearest-exact") return Mode::NearestExact;
  return name == "bicubic" ? Mode::Bicubic : Mode::Bilinear;
}

insight::ImageReadMode read_mode(const std::string& name) {
  using Mode = insight::ImageReadMode;
  if (name == "GRAY") return Mode::Gray;
  if (name == "GRAY_ALPHA") return Mode::GrayAlpha;
  if (name == "RGB") return Mode::Rgb;
  if (name == "RGB_ALPHA") return Mode::Rgba;
  return Mode::Unchanged;
}

namespace ops = insight::ops;

ops::Overlap overlap_of(const Settings& s) {
  const std::string& name = s.at("kind");
  if (name == "giou") return ops::Overlap::Generalized;
  if (name == "diou") return ops::Overlap::Distance;
  return name == "ciou" ? ops::Overlap::Complete : ops::Overlap::Plain;
}

ops::BoxFormat format_of(const std::string& name) {
  if (name == "xywh") return ops::BoxFormat::Xywh;
  return name == "cxcywh" ? ops::BoxFormat::Cxcywh : ops::BoxFormat::Xyxy;
}

// Cases hand over one array, so two sets of boxes arrive stacked: the first `n` rows, then the rest.
std::optional<pluss::Series> run_boxes(const std::string& op, const Settings& s, const pluss::Series& x) {
  const auto first = [&] { return x.slice(0, 0, integer(s, "n")); };
  const auto rest = [&] { return x.slice(0, integer(s, "n"), x.size(0)); };
  const auto weights = [&] {
    const std::vector<double> w = numbers(s.at("weights"));
    return std::array<double, 4>{w[0], w[1], w[2], w[3]};
  };
  if (op == "box_convert") return ops::box_convert(x, format_of(s.at("from")), format_of(s.at("to")));
  if (op == "box_area") return ops::box_area(x);
  if (op == "box_iou") return ops::box_iou(first(), rest(), overlap_of(s));
  if (op == "box_loss") return ops::box_loss(first(), rest(), overlap_of(s));
  if (op == "clip_boxes") return ops::clip_boxes(x, integer(s, "height"), integer(s, "width"));
  if (op == "encode_boxes") return ops::encode_boxes(first(), rest(), weights());
  if (op == "decode_boxes") return ops::decode_boxes(first(), rest(), weights());
  if (op == "nms" || op == "batched_nms") {
    const pluss::Series boxes = x.slice(1, 0, 4), scores = x.select(1, 4);
    const double threshold = std::stod(s.at("threshold"));
    if (op == "nms") return ops::nms(boxes, scores, threshold);
    return ops::batched_nms(boxes, scores, x.select(1, 5).to(pluss::ScalarType::Int64), threshold);
  }
  if (op == "grid_anchors") {
    return ops::grid_anchors(integer(s, "rows"), integer(s, "columns"), std::stod(s.at("stride")),
                             numbers(s.at("sizes")), numbers(s.at("ratios")), x.platform());
  }
  if (op == "match_boxes") {
    return ops::match_boxes(x, std::stod(s.at("high")), std::stod(s.at("low")), integer(s, "best") != 0);
  }
  if (op == "mask_boxes") return ops::mask_boxes(x);
  if (op == "focal") {
    return pluss::nn::losses::SigmoidFocal(first(), rest(),
                                           {.alpha = std::stod(s.at("alpha")), .gamma = std::stod(s.at("gamma"))});
  }
  if (op == "dice") {  // the class numbers ride along as one more channel
    const std::int64_t classes = x.size(1) - 1;
    return pluss::nn::losses::Dice(x.slice(1, 0, classes),
                                   x.select(1, classes).detach().to(pluss::ScalarType::Int64));
  }
  if (op.rfind("moved_", 0) == 0) {
    const insight::Boxes boxes{x, integer(s, "height"), integer(s, "width")};
    const std::vector<double> v = s.count("values") ? numbers(s.at("values")) : std::vector<double>{};
    const auto whole = [&](std::size_t i) { return static_cast<std::int64_t>(v.at(i)); };
    if (op == "moved_hflip") return insight::hflip(boxes).xyxy;
    if (op == "moved_vflip") return insight::vflip(boxes).xyxy;
    if (op == "moved_resize") return insight::resize(boxes, std::array<std::int64_t, 2>{whole(0), whole(1)}).xyxy;
    if (op == "moved_crop") return insight::crop(boxes, whole(0), whole(1), whole(2), whole(3)).xyxy;
    if (op == "moved_rotate") {
      insight::WarpOptions how;
      how.expand = integer(s, "expand") != 0;
      return insight::rotate(boxes, v.at(0), how).xyxy;
    }
    return insight::affine(boxes, v.at(0), {v.at(1), v.at(2)}, v.at(3), {v.at(4), v.at(5)}).xyxy;
  }
  if (op == "components") return ops::connected_components(x, integer(s, "diagonal") != 0);
  if (op == "pixel_shuffle") return pluss::ai::pixel_shuffle(x, integer(s, "factor"));
  if (op == "pixel_unshuffle") return pluss::ai::pixel_unshuffle(x, integer(s, "factor"));
  if (op == "psnr") return insight::psnr(x.select(0, 0), x.select(0, 1), std::stod(s.at("peak")));
  if (op == "ssim") return insight::ssim(x.select(0, 0), x.select(0, 1), {.peak = std::stod(s.at("peak"))});
  return std::nullopt;
}

pluss::Series run(const std::string& op, const Settings& s, const pluss::Series& x) {
  if (auto boxes = run_boxes(op, s, x)) return *boxes;
  if (op == "decode") return insight::decode(x, read_mode(s.at("mode")));
  if (op == "encode_jpeg") return insight::encode_jpeg(x, static_cast<int>(integer(s, "quality")));
  if (op == "encode_png") return insight::encode_png(x, static_cast<int>(integer(s, "level")));
  if (op == "resize") {
    return insight::resize(x, pair_of(s, "size"), {interpolation(s.at("mode")), integer(s, "aa") != 0});
  }
  if (op == "resize_edge") {
    std::optional<std::int64_t> longest;
    if (s.count("max")) longest = integer(s, "max");
    return insight::resize(x, integer(s, "size"), {interpolation(s.at("mode")), integer(s, "aa") != 0}, longest);
  }
  if (op == "crop") return insight::crop(x, integer(s, "top"), integer(s, "left"), integer(s, "height"), integer(s, "width"));
  if (op == "center_crop") return insight::center_crop(x, pair_of(s, "size"));
  if (op == "hflip") return insight::hflip(x);
  if (op == "vflip") return insight::vflip(x);
  if (op == "to_dtype") return insight::to_dtype(x, parity::dtype_of(s.at("dtype")), integer(s, "scale") != 0);
  if (op == "normalize") {
    const std::vector<double> mean = numbers(s.at("mean"));
    const std::vector<double> std = numbers(s.at("std"));
    return insight::normalize(x, mean, std);
  }
  if (op == "grayscale") return insight::grayscale(x, integer(s, "channels"));
  if (op == "brightness") return insight::adjust_brightness(x, std::stod(s.at("factor")));
  if (op == "contrast") return insight::adjust_contrast(x, std::stod(s.at("factor")));
  if (op == "saturation") return insight::adjust_saturation(x, std::stod(s.at("factor")));
  if (op == "hue") return insight::adjust_hue(x, std::stod(s.at("factor")));
  if (op == "rotate" || op == "affine") {
    insight::WarpOptions how;
    how.mode = interpolation(s.at("mode"));
    if (s.count("fill")) how.fill = numbers(s.at("fill"));
    if (s.count("center")) {
      const std::vector<double> c = numbers(s.at("center"));
      how.center = {c[0], c[1]};
    }
    if (op == "rotate") {
      how.expand = integer(s, "expand") != 0;
      return insight::rotate(x, std::stod(s.at("angle")), how);
    }
    const std::vector<double> move = numbers(s.at("translate"));
    const std::vector<double> shear = numbers(s.at("shear"));
    return insight::affine(x, std::stod(s.at("angle")), {move[0], move[1]}, std::stod(s.at("scale")),
                          {shear[0], shear[1]}, how);
  }
  PLUSS_FAIL("parity: unknown operation " + op);
}

}  // namespace

int main(int argc, char** argv) { return parity::run_cases(argc, argv, run); }
