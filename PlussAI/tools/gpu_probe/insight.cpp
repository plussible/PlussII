// Runs the NodeV transforms and ops on the platform named by argv[1] (cpu, mps or cuda), each against the CPU's answer,
// and prints one line per case: where the result lives and how far it is from the CPU. Not part of the CMake build.
#include <pluss/ai/insight.h>
#include <pluss/detail/result_read.h>

#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace vis = pluss::ai::insight;
using pluss::Series;

namespace {

Series image_on(pluss::Platform p) {
  return pluss::series::rand({3, 48, 64}, pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU), 5).to(p);
}

Series boxes_on(pluss::Platform p) {
  const std::vector<float> v = {10, 10, 50, 50, 12, 12, 52, 48, 60, 5, 90, 40, 8, 8, 30, 30, 70, 20, 95, 60};
  return pluss::make_series(v, std::vector<std::int64_t>{5, 4}).to(p);
}

Series scores_on(pluss::Platform p) {
  return pluss::make_series(std::vector<float>{0.9F, 0.8F, 0.7F, 0.6F, 0.5F}, std::vector<std::int64_t>{5}).to(p);
}

Series mask_on(pluss::Platform p) {
  std::vector<float> v(10 * 12, 0.0F);
  for (int y = 1; y < 4; ++y) for (int x = 1; x < 5; ++x) v[static_cast<std::size_t>(y * 12 + x)] = 1.0F;
  for (int y = 6; y < 9; ++y) for (int x = 6; x < 11; ++x) v[static_cast<std::size_t>(y * 12 + x)] = 1.0F;
  return pluss::make_series(v, std::vector<std::int64_t>{10, 12}).to(p);
}

}  // namespace

int main(int argc, char** argv) {
  const std::string target = argc > 1 ? argv[1] : "cpu";
  const std::string only = argc > 2 ? argv[2] : "";
  const pluss::Platform platform = target == "cpu" ? pluss::pCPU : (target == "mps" ? pluss::pMPS : pluss::pCUDA);
  int failures = 0;
  const auto run = [&](const char* name, const std::function<Series(pluss::Platform)>& body, double tolerance = 1e-4) {
    if (!only.empty() && std::string(name).find(only) == std::string::npos) return;
    try {
      const Series reference = body(pluss::pCPU);
      const Series got = body(platform);
      const bool here = got.platform() == platform;
      const pluss::detail::ResultRead reading;
      const Series a = reference.to(pluss::pCPU, pluss::ScalarType::Float64).reshape({reference.numel()});
      const Series b = got.to(pluss::pCPU, pluss::ScalarType::Float64).reshape({got.numel()});
      double worst = a.numel() == b.numel() ? 0.0 : 1e30;
      if (a.numel() == b.numel() && a.numel() > 0) worst = a.sub(b).abs().amax().item<double>();
      const bool ok = here && worst <= tolerance;
      if (!ok) ++failures;
      std::cout << name << " | " << (ok ? "OK" : "FAIL") << " out=" << (here ? "target" : "elsewhere") << " maxdiff=" << worst << std::endl;
    } catch (const std::exception& e) {
      ++failures;
      std::string message = e.what();
      std::cout << name << " | FAIL " << message.substr(0, 300) << std::endl;
    }
  };
  using vis::ResizeOptions;
  run("resize bilinear antialias", [](pluss::Platform p) { return vis::resize(image_on(p), std::array<std::int64_t, 2>{24, 32}); });
  run("resize bilinear up", [](pluss::Platform p) { return vis::resize(image_on(p), std::array<std::int64_t, 2>{96, 128}, ResizeOptions{.antialias = false}); });
  run("resize shorter edge", [](pluss::Platform p) { return vis::resize(image_on(p), std::int64_t{32}); });
  run("crop", [](pluss::Platform p) { return vis::crop(image_on(p), 4, 6, 20, 30); });
  run("center_crop", [](pluss::Platform p) { return vis::center_crop(image_on(p), std::array<std::int64_t, 2>{32, 32}); });
  run("resized_crop", [](pluss::Platform p) { return vis::resized_crop(image_on(p), 2, 3, 30, 40, std::array<std::int64_t, 2>{16, 16}); });
  run("hflip", [](pluss::Platform p) { return vis::hflip(image_on(p)); });
  run("vflip", [](pluss::Platform p) { return vis::vflip(image_on(p)); });
  run("rotate", [](pluss::Platform p) { return vis::rotate(image_on(p), 30.0, vis::WarpOptions{.mode = pluss::ai::InterpolationMode::Bilinear}); });
  run("rotate expand", [](pluss::Platform p) { return vis::rotate(image_on(p), 45.0, vis::WarpOptions{.expand = true}); });
  run("affine", [](pluss::Platform p) { return vis::affine(image_on(p), 15.0, {2.0, -3.0}, 1.1, {5.0, 0.0}, vis::WarpOptions{.mode = pluss::ai::InterpolationMode::Bilinear}); });
  run("normalize", [](pluss::Platform p) { return vis::normalize(image_on(p), {0.485, 0.456, 0.406}, {0.229, 0.224, 0.225}); });
  run("to_dtype scale", [](pluss::Platform p) { return vis::to_dtype(vis::to_dtype(image_on(p), pluss::ScalarType::UInt8, true), pluss::ScalarType::Float32, true); });
  run("grayscale", [](pluss::Platform p) { return vis::grayscale(image_on(p)); });
  run("adjust_brightness", [](pluss::Platform p) { return vis::adjust_brightness(image_on(p), 1.3); });
  run("adjust_contrast", [](pluss::Platform p) { return vis::adjust_contrast(image_on(p), 1.2); });
  run("adjust_saturation", [](pluss::Platform p) { return vis::adjust_saturation(image_on(p), 0.8); });
  run("adjust_hue", [](pluss::Platform p) { return vis::adjust_hue(image_on(p), 0.1); });
  run("box_convert", [](pluss::Platform p) { return vis::ops::box_convert(boxes_on(p), vis::ops::BoxFormat::Xyxy, vis::ops::BoxFormat::Cxcywh); });
  run("box_area", [](pluss::Platform p) { return vis::ops::box_area(boxes_on(p)); });
  run("box_iou", [](pluss::Platform p) { return vis::ops::box_iou(boxes_on(p), boxes_on(p)); });
  run("box_iou complete", [](pluss::Platform p) { return vis::ops::box_iou(boxes_on(p), boxes_on(p), vis::ops::Overlap::Complete); });
  run("nms", [](pluss::Platform p) { return vis::ops::nms(boxes_on(p), scores_on(p), 0.5); });
  run("batched_nms", [](pluss::Platform p) {
    return vis::ops::batched_nms(boxes_on(p), scores_on(p), pluss::make_series(std::vector<std::int64_t>{0, 0, 1, 1, 0}, std::vector<std::int64_t>{5}).to(p), 0.5);
  });
  run("grid_anchors", [](pluss::Platform p) { return vis::ops::grid_anchors(4, 5, 16.0, {32.0, 64.0}, {0.5, 1.0, 2.0}, p); });
  run("encode/decode boxes", [](pluss::Platform p) {
    const Series anchors = vis::ops::grid_anchors(2, 2, 32.0, {40.0}, {1.0}, p);
    const Series b = pluss::make_series(std::vector<float>{5, 5, 45, 45, 20, 20, 70, 60, 40, 10, 80, 50, 0, 0, 30, 30}, std::vector<std::int64_t>{4, 4}).to(p);
    return vis::ops::decode_boxes(vis::ops::encode_boxes(b, anchors), anchors);
  });
  run("match_boxes", [](pluss::Platform p) {
    const Series anchors = vis::ops::grid_anchors(3, 3, 24.0, {40.0}, {1.0}, p);
    return vis::ops::match_boxes(vis::ops::box_iou(boxes_on(p), anchors));
  });
  run("connected_components", [](pluss::Platform p) { return vis::ops::connected_components(mask_on(p)); });
  return failures == 0 ? 0 : 1;
}
