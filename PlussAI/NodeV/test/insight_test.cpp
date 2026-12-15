// pluss::ai::insight: codecs round trip, and transforms against values taken from torchvision 0.21. The broad
// comparison with torchvision is parity/run_parity.py.

#include <pluss/pluss.h>
#include <pluss/ai/ice/insight.h>
#include <pluss/ai/insight.h>
#include <pluss/tils/kit/json.h>

#include "CodeM/core/Series.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

#include "../../test/gpu_places.h"

namespace {

namespace insight = pluss::ai::insight;
using pluss::ScalarType;
using pluss::Series;

Series bytes_image() {
  return (pluss::series::make(std::vector<double>{0, 1, 4, 9, 16, 8, 2, 15, 13, 13, 15, 2, 8, 16, 9, 4, 1, 0, 1, 4}) * 15.0)
      .to(ScalarType::UInt8)
      .reshape({1, 4, 5});
}

std::vector<double> values(const Series& x) { return x.to(ScalarType::Float64).contiguous().reshape({x.numel()}).items<double>(); }

}  // namespace

TEST_CASE("transforms match torchvision") {
  const Series image = bytes_image();
  CHECK(values(insight::resize(image, {3, 2})) == std::vector<double>{51, 160, 116, 182, 55, 69});
  CHECK(values(insight::center_crop(image, {2, 2})) == std::vector<double>{225, 195, 120, 240});
  CHECK(values(insight::center_crop(image, {5, 6})) ==
        std::vector<double>{0, 15, 60, 135, 240, 0, 120, 30, 225, 195, 195, 0, 225, 30, 120,
                            240, 135, 0, 60, 15, 0, 15, 60, 0, 0, 0, 0, 0, 0, 0});
  CHECK(values(insight::hflip(image))[0] == 240);
  const Series rgb = pluss::series::make(std::vector<double>{10, 200, 100, 30, 250, 60})
                         .to(ScalarType::UInt8)
                         .reshape({3, 1, 2});
  CHECK(values(insight::grayscale(rgb)) == std::vector<double>{90, 84});
  const Series floats = insight::to_dtype(rgb, ScalarType::Float32, true);
  CHECK(values(insight::to_dtype(floats, ScalarType::UInt8, true)) == values(rgb));
  const std::vector<double> mean{0.5};
  const std::vector<double> spread{0.25};
  CHECK(values(insight::normalize(floats, mean, spread))[0] == static_cast<double>((10.0f * (1.0f / 255.0f) - 0.5f) / 0.25f));
  CHECK_THROWS_AS(insight::normalize(rgb, mean, spread), pluss::Error);
}

TEST_CASE("PNG round trips exactly and JPEG keeps the shape") {
  const Series image = (pluss::series::arange(0, 3 * 16 * 24, 1) * 7.0).fmod(256.0).to(ScalarType::UInt8).reshape({3, 16, 24});
  const Series png = insight::decode(insight::encode_png(image));
  CHECK(values(png) == values(image));
  CHECK(insight::decode(insight::encode_png(image), insight::ImageReadMode::Gray).size(0) == 1);
  CHECK(insight::decode(insight::encode_png(image), insight::ImageReadMode::Rgba).size(0) == 4);

  const std::filesystem::path file = std::filesystem::temp_directory_path() / "pluss_insight_test.jpg";
  insight::save(file.string(), image);
  const Series jpeg = insight::load(file.string());
  CHECK(jpeg.size(0) == 3);
  CHECK(jpeg.size(2) == 24);
  std::filesystem::remove(file);

  CHECK_THROWS_AS(insight::load("no_such_file.png"), pluss::Error);
  CHECK_THROWS_AS(insight::decode(image.reshape({image.numel()})), pluss::Error);
  const Series whole = insight::encode_jpeg(image);
  CHECK_THROWS_AS(insight::decode(whole.slice(0, 0, whole.numel() / 2)), pluss::Error);
}

TEST_CASE("TIFF and lossless WebP round trip, and lossy WebP keeps the shape") {
  const Series grey = bytes_image();
  const Series colour = grey.unite({insight::hflip(grey), insight::vflip(grey)}, 0).contiguous();
  for (const Series& image : {grey, colour}) {
    for (const int level : {0, 6}) CHECK(values(insight::decode(insight::encode_tiff(image, level))) == values(image));
    // WebP stores colour only, so a grey image comes back through its grey reading.
    const auto mode = image.size(0) == 1 ? insight::ImageReadMode::Gray : insight::ImageReadMode::Unchanged;
    CHECK(values(insight::decode(insight::encode_webp(image, 75, true), mode)) == values(image));
    CHECK(insight::decode(insight::encode_webp(image), mode).sizes() == image.sizes());
  }
  for (const char* name : {"insight_test.tiff", "insight_test.webp"}) {
    const std::string file = (std::filesystem::temp_directory_path() / name).string();
    insight::save(file, colour);
    CHECK(insight::load(file).sizes() == colour.sizes());
    std::filesystem::remove(file);
  }
}

TEST_CASE("16-bit PNG and TIFF and floating-point TIFF round trip with their type") {
  const Series wide = (bytes_image().to(ScalarType::UInt16) * 257).to(ScalarType::UInt16);
  const Series colour = wide.expand({3, 4, 5}).contiguous();
  const Series real = bytes_image().to(ScalarType::Float32) / 255.0f;
  const Series real_colour = real.expand({3, 4, 5}).contiguous();
  for (const Series& image : {wide, colour}) {
    for (const auto& file : {insight::encode_png(image), insight::encode_tiff(image)}) {
      const Series back = insight::decode(file);
      CHECK(back.scalar_type() == ScalarType::UInt16);
      CHECK(back.equal(image));
    }
  }
  for (const Series& image : {real, real_colour}) {
    const Series back = insight::decode(insight::encode_tiff(image));
    CHECK(back.scalar_type() == ScalarType::Float32);
    CHECK(back.equal(image));
  }
  CHECK_THROWS_AS(insight::encode_png(real), pluss::Error);
  CHECK_THROWS_AS(insight::encode_jpeg(wide), pluss::Error);
}

TEST_CASE("an animated GIF gives one picture per frame") {
  // Two 2 by 1 frames: red and blue, then only the left pixel changed to blue, the right one left as it was.
  const std::vector<double> file{
      'G', 'I', 'F', '8', '9', 'a', 2, 0, 1, 0, 0x80, 0, 0, 255, 0, 0, 0, 0, 255,
      0x2C, 0, 0, 0, 0, 2, 0, 1, 0, 0, 2, 2, 0x44, 0x0A, 0,
      0x2C, 0, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x4C, 0x01, 0,
      0x3B};
  const Series bytes = pluss::series::make(file).to(ScalarType::UInt8);
  const Series frames = insight::decode(bytes);
  REQUIRE(frames.dim() == 4);
  CHECK(values(frames) == std::vector<double>{255, 0, 0, 0, 0, 255, 0, 0, 0, 0, 255, 255});
  CHECK_THROWS_AS(insight::decode(bytes.slice(0, 0, 25).contiguous()), pluss::Error);
}

TEST_CASE("GIF writing keeps up to 256 colours exactly, and animations keep their frames") {
  const Series red = bytes_image();
  const Series colour = red.unite({insight::hflip(red), insight::vflip(red)}, 0).contiguous();
  CHECK(values(insight::decode(insight::encode_gif(colour))) == values(colour));
  const auto frames = pluss::series::pile(std::vector<Series>{colour, insight::hflip(colour), colour}, 0);
  const Series back = insight::decode(insight::encode_gif(frames, 40));
  REQUIRE(back.sizes() == frames.sizes());
  CHECK(values(back) == values(frames));
  // 65536 colours become 256 near ones.
  const Series ramp = pluss::series::arange(0, 256, 1).to(ScalarType::UInt8);
  const Series rows = ramp.reshape({1, 256, 1}).expand({1, 256, 256});
  const Series columns = ramp.reshape({1, 1, 256}).expand({1, 256, 256});
  const Series many = rows.unite({columns, rows}, 0).contiguous();
  const Series near = insight::decode(insight::encode_gif(many));
  const Series gap = (near.to(ScalarType::Float32) - many.to(ScalarType::Float32)).abs();
  CHECK(gap.mean().item<float>() < 12.0f);
}

TEST_CASE("drawing colours exactly the pixels of each shape") {
  namespace draw = insight::draw;
  const Series black = pluss::series::zeros({1, 4, 5}, ScalarType::UInt8);
  const auto lit = [](const Series& x) {
    std::string out;
    const auto v = values(x);
    for (std::size_t i = 0; i < v.size(); ++i) out += (i % 5 == 0 && i > 0 ? std::string("/") : "") + (v[i] > 0 ? "#" : ".");
    return out;
  };
  CHECK(lit(draw::boxes(black, pluss::series::make(std::vector<double>{1, 0, 5, 4}).reshape({1, 4}), {.width = 1})) ==
        ".####/.#..#/.#..#/.####");
  CHECK(lit(draw::polygon(black, {{0, 0}, {5, 0}, {0, 4}})) == "####./###../##.../#....");
  CHECK(lit(draw::line(black, {{0.5, 0.5}, {3.5, 3.5}})) == "#..../.#.../..#../...#.");
  CHECK(lit(draw::ellipse(black, {2.5, 2}, 2, 2)) == ".###./.###./.###./.###.");
  // Off the picture is not an error; a colour per channel and half cover blend.
  const Series rgb = pluss::series::zeros({3, 2, 2}, ScalarType::UInt8);
  const Series mask = pluss::series::make(std::vector<double>{1, 0, 0, 0}).to(ScalarType::Bool).reshape({2, 2});
  CHECK(values(draw::paint(rgb, mask, {.color = {200, 100, 50}, .opacity = 0.5})) ==
        std::vector<double>{100, 0, 0, 0, 50, 0, 0, 0, 25, 0, 0, 0});
  CHECK(values(draw::ellipse(rgb, {100, 100}, 1, 1)) == values(rgb));
  const Series pictures = pluss::series::ones({3, 1, 2, 2}, ScalarType::Float32);
  const Series sheet = draw::grid(pictures, 2, 1);
  CHECK(sheet.sizes() == pluss::series::zeros({1, 7, 7}).sizes());
  CHECK(sheet.sum().item<float>() == 12.0f);
  for (const auto& gpu : gpu_places::all()) {
    const Series there = draw::polygon(black.to(gpu.platform), {{0, 0}, {5, 0}, {0, 4}});
    CHECK(there.platform() == gpu.platform);
    CHECK(values(there.to(pluss::pCPU)) == values(draw::polygon(black, {{0, 0}, {5, 0}, {0, 4}})));
  }
}

TEST_CASE("text colours the pixels of its letters") {
  const Series blank = (pluss::series::arange(0, 20 * 30, 1) * 0.0).to(ScalarType::UInt8).reshape({1, 20, 30});
  // "T" is a bar on top and a stem in the middle: columns of 2, 1, 7, 1 and 2 pixels.
  const Series t = insight::draw::text(blank, "T", {3, 2});
  CHECK(t.to(ScalarType::Float32).sum().item<float>() == 255.0f * 13);
  CHECK(values(t.select(1, 2).slice(1, 3, 8)) == std::vector<double>{255, 255, 255, 255, 255});
  CHECK(values(insight::draw::text(blank, "T", {3, 2}, {}, 2)).size() == 600);
  CHECK(insight::draw::text(blank, "T", {3, 2}, {}, 2).to(ScalarType::Float32).sum().item<float>() == 255.0f * 13 * 4);
  CHECK(insight::draw::text_size("ab\ncd").x == 11);
  CHECK(insight::draw::text_size("ab\ncd").y == 17);
  // Characters outside ASCII show as "?", one each, and what falls outside the picture is left out.
  CHECK(values(insight::draw::text(blank, "\xc3\xa9", {0, 0})) == values(insight::draw::text(blank, "?", {0, 0})));
  CHECK_NOTHROW(insight::draw::text(blank, "far too long to fit", {-7, 18}));

  const Series box = pluss::series::make(std::vector<double>{2, 10, 28, 19}).to(ScalarType::Float32).reshape({1, 4});
  const Series named = insight::draw::labelled_boxes(blank, box, {"T"}, {.width = 1});
  CHECK(values(named)[0 * 30 + 2] == 255);  // the tag sits on the box
  CHECK(values(named)[1 * 30 + 5] == 0);    // the stem of the black letter
  CHECK_THROWS_AS(insight::draw::labelled_boxes(blank, box, {}), pluss::Error);
}

TEST_CASE("random augmentations repeat with a seed and stay within their ranges") {
  const Series image = (pluss::series::arange(0, 3 * 20 * 30, 1) * 7.0).fmod(256.0).to(ScalarType::UInt8).reshape({3, 20, 30});

  const auto all = [&](unsigned seed) {
    pluss::rng_seed(seed);
    Series x = insight::random::resized_crop(image, {16, 16});
    x = insight::random::hflip(x);
    x = insight::random::affine(x, {.degrees = 20, .translate = {0.1, 0.1}, .scale = {0.9, 1.1}, .shear = 5});
    x = insight::random::rotate(x, 15);
    x = insight::random::color_jitter(x, {.brightness = 0.4, .contrast = 0.4, .saturation = 0.4, .hue = 0.1});
    return values(insight::random::crop(x, {12, 12}));
  };
  CHECK(all(1) == all(1));
  CHECK(all(1) != all(2));
  CHECK(all(1).size() == 3 * 12 * 12);

  // A seed of its own fixes a call, whatever pluss's sequence is at.
  CHECK(values(insight::random::rotate(image, 40, {}, 11)) == values(insight::random::rotate(image, 40, {}, 11)));
  CHECK(values(insight::random::hflip(image, 0.0)) == values(image));
  CHECK(values(insight::random::vflip(image, 1.0)) == values(insight::vflip(image)));
  CHECK(values(insight::random::color_jitter(image, {})) == values(image));
  CHECK(values(insight::random::rotate(image, 0)) == values(image));
  CHECK(values(insight::random::affine(image, {})) == values(image));
  CHECK(values(insight::random::crop(image, {20, 30})) == values(image));

  // A range with no window that fits falls back to the largest central one of an allowed shape.
  const Series central = insight::random::resized_crop(image, {20, 20}, {.scale = {4, 4}, .ratio = {1, 1}});
  CHECK(values(central) == values(insight::resized_crop(image, 0, 5, 20, 20, {20, 20})));

  CHECK_THROWS_AS(insight::random::crop(image, {21, 30}), pluss::Error);
  CHECK_THROWS_AS(insight::random::hflip(image, 1.5), pluss::Error);
  CHECK_THROWS_AS(insight::random::color_jitter(image, {.hue = 0.6}), pluss::Error);
  CHECK_THROWS_AS(insight::affine(image, 0, {0, 0}, 0.0, {0, 0}), pluss::Error);

  for (const auto& gpu : gpu_places::all()) {
    const Series floats = insight::to_dtype(image, ScalarType::Float32, true);
    const Series host = insight::random::rotate(floats, 30, {.mode = pluss::ai::InterpolationMode::Bilinear}, 5);
    const Series device =
        insight::random::rotate(floats.to(gpu.platform), 30, {.mode = pluss::ai::InterpolationMode::Bilinear}, 5);
    CHECK(device.platform() == gpu.platform);
    CHECK((device.to(pluss::pCPU) - host).abs().max().item<float>() < 1e-5f);
  }
}

namespace {

namespace ops = insight::ops;
namespace ice = pluss::ai::ice;
using Catch::Approx;

Series boxes_of(const std::vector<double>& values) {
  return pluss::series::make(values).to(ScalarType::Float32).reshape({static_cast<std::int64_t>(values.size() / 4), 4});
}

ops::Objects objects_of(const std::vector<double>& boxes, const std::vector<std::int64_t>& labels,
                        const std::vector<double>& scores = {}) {
  return {boxes_of(boxes), pluss::make_series(labels, {static_cast<std::int64_t>(labels.size())}),
          scores.empty() ? Series() : pluss::series::make(scores).to(ScalarType::Float32)};
}

std::vector<pluss::Platform> every_place() {
  std::vector<pluss::Platform> places{pluss::pCPU};
  for (const auto& gpu : gpu_places::all()) places.push_back(gpu.platform);
  return places;
}

// A YOLO folder of three 40x20 pictures with two, no and one object.
std::filesystem::path detection_folder() {
  const auto root = std::filesystem::temp_directory_path() / "pluss_detection_test";
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root / "images");
  std::filesystem::create_directories(root / "labels");
  const Series blank = (pluss::series::arange(0, 20 * 40, 1) * 0.0).to(ScalarType::UInt8).reshape({1, 20, 40});
  for (const char* name : {"a", "b", "c"}) {
    insight::save((root / "images" / (std::string(name) + ".png")).string(), blank);
  }
  std::ofstream(root / "classes.txt") << "dot\nline\n";
  std::ofstream(root / "labels" / "a.txt") << "0 0.25 0.5 0.5 0.5\n1 0.75 0.5 0.25 1.0\n";
  std::ofstream(root / "labels" / "c.txt") << "1 0.5 0.5 1.0 1.0\n";
  return root;
}

}  // namespace

TEST_CASE("box operations, suppression and matching, on every device") {
  for (const auto place : every_place()) {
    const Series a = boxes_of({0, 0, 10, 10, 20, 20, 30, 30}).to(place);
    const Series b = boxes_of({0, 0, 10, 5}).to(place);
    const auto iou = values(ops::box_iou(a, b).to(pluss::pCPU));
    CHECK(iou[0] == Approx(0.5));
    CHECK(iou[1] == Approx(0.0));
    CHECK(values(ops::box_area(a).to(pluss::pCPU)) == std::vector<double>{100, 100});
    CHECK(values(ops::box_convert(b, ops::BoxFormat::Xyxy, ops::BoxFormat::Cxcywh).to(pluss::pCPU)) ==
          std::vector<double>{5, 2.5, 10, 5});

    const Series many = boxes_of({0, 0, 10, 10, 1, 0, 11, 10, 50, 50, 60, 60}).to(place);
    const Series scores = pluss::series::make(std::vector<double>{0.5, 0.9, 0.7}).to(ScalarType::Float32).to(place);
    CHECK(ops::nms(many, scores, 0.5).to(pluss::pCPU).items<std::int64_t>() == std::vector<std::int64_t>{1, 2});
    const Series groups = pluss::make_series(std::vector<std::int64_t>{0, 1, 0}, {3}).to(place);
    CHECK(ops::batched_nms(many, scores, groups, 0.5).to(pluss::pCPU).items<std::int64_t>() ==
          std::vector<std::int64_t>{1, 2, 0});

    const Series anchors = boxes_of({0, 0, 8, 8, 8, 8, 24, 24}).to(place);
    const Series targets = boxes_of({1, 1, 9, 12, 6, 9, 20, 30}).to(place);
    const auto back = values(ops::decode_boxes(ops::encode_boxes(targets, anchors), anchors).to(pluss::pCPU));
    const auto want = values(targets.to(pluss::pCPU));
    for (std::size_t i = 0; i < want.size(); ++i) CHECK(back[i] == Approx(want[i]).margin(1e-4));
  }
}

TEST_CASE("connected components number the objects of a mask") {
  const std::vector<std::int64_t> pixels{1, 1, 0, 0, 1,
                                         0, 0, 0, 0, 1,
                                         0, 1, 0, 1, 0};
  for (const auto place : every_place()) {
    const Series mask = pluss::make_series(pixels, {3, 5}).to(place);
    CHECK(ops::connected_components(mask).to(pluss::pCPU).reshape({-1}).items<std::int64_t>() ==
          std::vector<std::int64_t>{1, 1, 0, 0, 2, 0, 0, 0, 0, 2, 0, 3, 0, 4, 0});
    CHECK(ops::connected_components(mask, true).to(pluss::pCPU).max().item<std::int64_t>() == 3);
  }
}

TEST_CASE("mean average precision on cases worked by hand") {
  const std::vector<double> truth{0, 0, 10, 10};
  const auto score = [&](const ops::Objects& found) {
    insight::DetectionMetric metric;
    metric.add(found, objects_of(truth, {0}));
    return metric.compute();
  };
  CHECK(score(objects_of(truth, {0}, {0.9})).map == Approx(1.0));
  // Overlap 0.62: right at the thresholds 0.5, 0.55 and 0.6 only.
  const auto loose = score(objects_of({0, 0, 10, 6.2}, {0}, {0.9}));
  CHECK(loose.map == Approx(0.3));
  CHECK(loose.map50 == Approx(1.0));
  CHECK(loose.map75 == Approx(0.0));
  // A wrong box scored above the right one halves the precision.
  CHECK(score(objects_of({20, 20, 30, 30, 0, 0, 10, 10}, {0, 0}, {0.9, 0.8})).map == Approx(0.5));
  CHECK(score(objects_of(truth, {1}, {0.9})).map == Approx(0.0));
}

TEST_CASE("detection folders and COCO files give pictures, objects and counts") {
  const auto root = detection_folder();
  const insight::DetectionFolder data(root.string(), {.mode = insight::ImageReadMode::Gray});
  CHECK(data.classes() == std::vector<std::string>{"dot", "line"});
  REQUIRE(data.size() == 3);
  pluss::loader::DataLoader batches(data, {.batch_size = 3});
  for (const auto& batch : batches) {
    CHECK(batch.x().sizes() == std::vector<std::int64_t>{3, 1, 20, 40});
    CHECK(batch[2].items<std::int64_t>() == std::vector<std::int64_t>{2, 0, 1});
    const auto split = insight::split_objects(batch[1], batch[2]);
    CHECK(values(split[0].boxes) == std::vector<double>{0, 5, 20, 15, 25, 0, 35, 20});
    CHECK(split[0].labels.items<std::int64_t>() == std::vector<std::int64_t>{0, 1});
    CHECK(split[1].boxes.size(0) == 0);
  }

  // The same folder through an augmentation: a certain flip moves the boxes with the picture.
  const ice::insight::Augment flip{{ice::insight::hflip(1.0), ice::insight::resize({40, 80})}};
  const insight::DetectionFolder flipped(root.string(), {.mode = insight::ImageReadMode::Gray, .transform = flip});
  const auto sample = flipped.get(0);
  CHECK(sample.x().sizes() == std::vector<std::int64_t>{1, 1, 40, 80});
  CHECK(values(sample[1]) == std::vector<double>{0, 40, 10, 80, 30, 1, 10, 0, 30, 40});
  const ice::insight::Augment own{{[](const Series& x, std::uint64_t, bool) { return x; }}};
  const insight::DetectionFolder refused(root.string(), {.mode = insight::ImageReadMode::Gray, .transform = own});
  CHECK_THROWS_AS(refused.get(0), pluss::Error);

  std::ofstream(root / "coco.json") << R"({"images": [{"id": 7, "file_name": "a.png"}, {"id": 3, "file_name": "b.png"}],
    "categories": [{"id": 9, "name": "bäll"}, {"id": 2, "name": "bat"}],
    "annotations": [{"image_id": 7, "category_id": 9, "bbox": [1, 2, 3, 4], "iscrowd": 0},
                    {"image_id": 7, "category_id": 2, "bbox": [0, 0, 5, 5], "iscrowd": 1}]})";
  const insight::CocoDetection coco((root / "images").string(), (root / "coco.json").string());
  CHECK(coco.classes() == std::vector<std::string>{"bat", "b\xc3\xa4ll"});
  CHECK(values(coco.objects(0).boxes) == std::vector<double>{1, 2, 4, 6});
  CHECK(coco.objects(0).labels.items<std::int64_t>() == std::vector<std::int64_t>{1});
  CHECK(coco.objects(1).boxes.size(0) == 0);
  CHECK_THROWS_AS(pluss::json::read("{\"a\": 1,}"), pluss::Error);
  CHECK_THROWS_AS(pluss::json::read("[1] 2"), pluss::Error);
}

TEST_CASE("U-Net keeps the picture's size, odd ones too, and gives the same on a GPU") {
  pluss::rng_seed(3);
  ice::models::UNet net({.classes = 3, .channels = 1, .width = 8, .depth = 2});
  net.eval();
  const Series x = pluss::series::rand({2, 1, 17, 22}, ScalarType::Float32, 5);
  const Series expected = net.forward(x);
  CHECK(expected.sizes() == std::vector<std::int64_t>{2, 3, 17, 22});
  CHECK_THROWS_AS(net.forward(pluss::series::rand({1, 1, 3, 3}, ScalarType::Float32, 5)), pluss::Error);
  for (const auto& gpu : gpu_places::all()) {
    net.to(gpu.platform);
    const Series got = net.forward(x.to(gpu.platform)).to(pluss::pCPU);
    CHECK((got - expected).abs().max().item<float>() < 1e-4f);
    net.to(pluss::pCPU);
  }
}

TEST_CASE("the detector learns a few pictures, on every device") {
  const auto root = std::filesystem::temp_directory_path() / "pluss_detector_test";
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root / "images");
  std::filesystem::create_directories(root / "labels");
  // Four 64x64 pictures with a bright square, and one with nothing in it.
  for (int i = 0; i < 5; ++i) {
    std::vector<std::int64_t> pixels(64 * 64, 20);
    const std::int64_t top = 6 + 9 * i, left = 40 - 8 * i;
    if (i < 4) {
      for (std::int64_t y = top; y < top + 20; ++y) {
        for (std::int64_t x = left; x < left + 20; ++x) pixels[y * 64 + x] = 220;
      }
      std::ofstream(root / "labels" / (std::to_string(i) + ".txt"))
          << "0 " << (left + 10) / 64.0 << ' ' << (top + 10) / 64.0 << ' ' << 20 / 64.0 << ' ' << 20 / 64.0 << '\n';
    }
    insight::save((root / "images" / (std::to_string(i) + ".png")).string(),
                 pluss::make_series(pixels, {1, 64, 64}).to(ScalarType::UInt8));
  }
  const insight::DetectionFolder data(root.string(), {.mode = insight::ImageReadMode::Gray});

  std::vector<ice::TrainPlatform> runs{ice::TrainPlatform::CPU};
  if (!gpu_places::all().empty()) runs.push_back(ice::TrainPlatform::Auto);
  for (const auto run : runs) {
    pluss::rng_seed(11);
    ice::models::Detector detector({.classes = 1, .channels = 1, .width = 32, .head_layers = 1});
    detector.learn(data, data,
                   {.batch_size = 5,
                    .learning_rate = 0.003,
                    .execution = {.max_epochs = 60, .platform = run}});
    const auto& epochs = detector.training_report().epochs;
    CHECK(epochs.back().train_loss < 0.5 * epochs.front().train_loss);
    const auto score = detector.evaluate(data);
    CHECK(score.map50 > 0.9);

    const auto found = detector.detect(data.get(0).x(), {.score = 0.3});
    REQUIRE(found.size() == 1);
    REQUIRE(found[0].boxes.size(0) >= 1);
    CHECK(ops::box_iou(found[0].boxes.slice(0, 0, 1), data.objects(0).boxes).max().item<float>() > 0.5f);
    CHECK_THROWS_AS(detector.assess(data, ice::LossKind::MSE), pluss::Error);

    const auto file = (root / "detector.model").string();
    detector.save(file);
    ice::models::Detector again({.classes = 1, .channels = 1, .width = 32, .head_layers = 1});
    again.load(file);
    const auto reloaded = again.detect(data.get(0).x(), {.score = 0.3});
    CHECK(values(reloaded[0].boxes).front() == Approx(values(found[0].boxes).front()).margin(0.01));
  }
}

TEST_CASE("dropout zeroes while training and passes through afterwards, on every device") {
  std::vector<pluss::Platform> places{pluss::pCPU};
  for (const auto& gpu : gpu_places::all()) places.push_back(gpu.platform);
  for (const pluss::Platform place : places) {
    const Series x = pluss::series::ones({20000}, ScalarType::Float32).to(place);
    pluss::nn::Dropout drop(0.25, 5);
    const Series first = drop->forward(x).to(pluss::pCPU);
    const Series second = drop->forward(x).to(pluss::pCPU);
    CHECK(first.eq(0.0).sum().item<std::int64_t>() == Approx(5000).margin(300));
    CHECK(first.max().item<float>() == Approx(1.0 / 0.75));
    CHECK(values(first) != values(second));  // a new mask each time
    pluss::nn::Dropout again(0.25, 5);
    CHECK(values(again->forward(x).to(pluss::pCPU)) == values(first));  // fixed by the seed
    drop->eval();
    CHECK(values(drop->forward(x).to(pluss::pCPU)) == values(x.to(pluss::pCPU)));
  }
  CHECK_THROWS_AS(pluss::nn::Dropout(1.5), pluss::Error);
}

TEST_CASE("pixel shuffle lays channels out as pixels, and unshuffle puts them back") {
  const Series x = pluss::series::arange(0, 8, 1).to(ScalarType::Float32).reshape({1, 8, 1, 1});
  const Series two = pluss::ai::pixel_shuffle(x, 2);
  CHECK(two.size(1) == 2);
  CHECK(values(two) == std::vector<double>{0, 1, 2, 3, 4, 5, 6, 7});
  const Series wide = pluss::series::rand({2, 12, 3, 5}, ScalarType::Float32, 3);
  std::vector<pluss::Platform> places{pluss::pCPU};
  for (const auto& gpu : gpu_places::all()) places.push_back(gpu.platform);
  for (const pluss::Platform place : places) {
    Series in = wide.clone().to(place);
    in.tracks_slope_(true);
    const Series larger = pluss::ai::pixel_shuffle(in, 2);
    CHECK(values(larger.to(pluss::pCPU)) == values(pluss::ai::pixel_shuffle(wide, 2)));
    CHECK(values(pluss::ai::pixel_unshuffle(larger, 2).to(pluss::pCPU)) == values(wide));
    larger.sum().reverse();
    CHECK(in.sensitivity().to(pluss::pCPU).min().item<float>() == 1.0f);
  }
  CHECK_THROWS_AS(pluss::ai::pixel_shuffle(wide, 5), pluss::Error);
  CHECK_THROWS_AS(pluss::ai::pixel_unshuffle(wide, 2), pluss::Error);
}

TEST_CASE("PSNR and SSIM of pictures, on every device") {
  const Series truth = pluss::series::rand({2, 3, 16, 20}, ScalarType::Float32, 4).mul(0.8);
  const Series off = truth + 0.1;
  std::vector<pluss::Platform> places{pluss::pCPU};
  for (const auto& gpu : gpu_places::all()) places.push_back(gpu.platform);
  for (const pluss::Platform place : places) {
    const auto decibels = values(insight::psnr(off.to(place), truth.to(place)).to(pluss::pCPU));
    REQUIRE(decibels.size() == 2);
    CHECK(decibels[0] == Approx(20.0).margin(1e-4));  // an error of 0.1 with a peak of 1
    for (const double v : values(insight::ssim(truth.to(place), truth.to(place)).to(pluss::pCPU))) {
      CHECK(v == Approx(1.0).margin(1e-5));
    }
    CHECK(values(insight::ssim(off.to(place), truth.to(place)).to(pluss::pCPU))[1] ==
          Approx(values(insight::ssim(off, truth))[1]).margin(1e-4));
    Series guess = off.clone().to(place);
    guess.tracks_slope_(true);
    insight::ssim(guess, truth.to(place)).mean().reverse();
    CHECK(guess.sensitivity().abs().max().item<float>() > 0.0f);
  }
  CHECK(insight::psnr(off.select(0, 0), truth.select(0, 0)).dim() == 0);
  CHECK_THROWS_AS(insight::ssim(truth, truth, {.window = 17}), pluss::Error);
  CHECK_THROWS_AS(insight::psnr(truth, truth.slice(0, 0, 1)), pluss::Error);
}

TEST_CASE("paired folders give inputs with their targets") {
  const auto root = std::filesystem::temp_directory_path() / "pluss_paired_test";
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root / "inputs");
  std::filesystem::create_directories(root / "targets");
  for (int i = 0; i < 2; ++i) {
    const std::string name = std::to_string(i) + ".png";
    insight::save((root / "inputs" / name).string(),
                 pluss::make_series(std::vector<std::int64_t>(4, 10 + i), {1, 2, 2}).to(ScalarType::UInt8));
    insight::save((root / "targets" / name).string(),
                 pluss::make_series(std::vector<std::int64_t>(16, 200 + i), {1, 4, 4}).to(ScalarType::UInt8));
  }
  const insight::PairedFolder pairs(root.string(), {.mode = insight::ImageReadMode::Gray});
  REQUIRE(pairs.size() == 2);
  const auto sample = pairs.get(1);
  CHECK(sample.fields[0].size(-1) == 2);
  CHECK(sample.fields[1].size(-1) == 4);
  CHECK(sample.fields[0].max().item<float>() == Approx(11 / 255.0));
  CHECK(sample.fields[1].max().item<float>() == Approx(201 / 255.0));

  const auto made = insight::PairedFolder::spoiled((root / "targets").string(),
                                                  [](const Series& clean) { return clean * 0.5; },
                                                  {.mode = insight::ImageReadMode::Gray});
  REQUIRE(made.size() == 2);
  CHECK(made.get(0).fields[0].max().item<float>() == Approx(100 / 255.0));
  CHECK(made.get(0).fields[1].max().item<float>() == Approx(200 / 255.0));

  std::filesystem::remove(root / "targets" / "1.png");
  CHECK_THROWS_AS(insight::PairedFolder(root.string()), pluss::Error);
}

TEST_CASE("the vision transformer learns which half is bright, on every device") {
  const auto pictures = [](std::int64_t n) {
    std::vector<float> pixels(static_cast<std::size_t>(n * 16 * 16), 0.1f);
    std::vector<std::int64_t> labels(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
      labels[i] = i % 2;
      for (std::int64_t y = 0; y < 16; ++y) {
        for (std::int64_t x = 0; x < 8; ++x) pixels[i * 256 + y * 16 + x + 8 * labels[i]] = 0.9f;
      }
    }
    return pluss::loader::SeriesDataset({pluss::make_series(pixels, {n, 1, 16, 16}), pluss::make_series(labels, {n})});
  };
  const auto data = pictures(32);
  const ice::models::VisionTransformerOptions small{
      .classes = 2, .image = 16, .patch = 4, .channels = 1, .width = 16, .depth = 2, .heads = 2, .mlp = 32, .dropout = 0.1};

  std::vector<ice::TrainPlatform> runs{ice::TrainPlatform::CPU};
  if (!gpu_places::all().empty()) runs.push_back(ice::TrainPlatform::Auto);
  for (const auto run : runs) {
    pluss::rng_seed(13);
    ice::models::VisionTransformer model(small);
    model.learn(data, data,
                {.batch_size = 8,
                 .learning_rate = 0.01,
                 .loss = ice::LossKind::CrossEntropy,
                 .execution = {.max_epochs = 12, .platform = run}});
    CHECK(model.assess(data, ice::LossKind::CrossEntropy).metric == Approx(1.0));

    const auto file = (std::filesystem::temp_directory_path() / "pluss_vit.model").string();
    model.save(file);
    ice::models::VisionTransformer again(small);
    again.load(file);
    CHECK(again.assess(data, ice::LossKind::CrossEntropy).metric == Approx(1.0));
  }
  ice::models::VisionTransformer model(small);
  const Series one = pluss::series::zeros({3, 1, 16, 16}, ScalarType::Float32);
  CHECK(model.features(one).size(1) == 17);
  CHECK_THROWS_AS(model.forward(pluss::series::zeros({1, 1, 20, 20}, ScalarType::Float32)), pluss::Error);
}

TEST_CASE("layers read inputs that start partway into their memory, on every device") {
  // Three values lie ahead of each input, so a device kernel that ignored where its input starts would read them.
  const auto part_way_in = [](std::vector<std::int64_t> shape, std::uint64_t seed, pluss::Platform place) {
    const Series wanted = pluss::series::rand(shape, ScalarType::Float32, seed);
    Series longer = pluss::series::arange(0, wanted.numel() + 3, 1).to(ScalarType::Float32);
    longer.slice(0, 3, longer.size(0)).copy_(wanted.reshape({wanted.numel()}));
    return longer.to(place).slice(0, 3, longer.size(0)).view(shape);
  };
  const auto run = [&](pluss::Platform at) {
    pluss::rng_seed(11);
    pluss::nn::Conv2d conv(2, 3, 3);
    pluss::nn::LSTM lstm(pluss::nn::LSTMOptions(4, 3));
    pluss::nn::GRU gru(pluss::nn::GRUOptions(4, 3));
    conv->to(at);
    lstm->to(at);
    gru->to(at);
    std::vector<double> out = values(conv->forward(part_way_in({1, 2, 5, 5}, 7, at)).to(pluss::pCPU));
    for (const double v : values(std::get<0>(lstm->forward(part_way_in({2, 3, 4}, 8, at))).to(pluss::pCPU))) out.push_back(v);
    for (const double v : values(std::get<0>(gru->forward(part_way_in({2, 3, 4}, 9, at))).to(pluss::pCPU))) out.push_back(v);
    for (const double v : values(insight::resize(part_way_in({1, 2, 6, 6}, 10, at), {9, 4}).to(pluss::pCPU))) out.push_back(v);
    return out;
  };
  const std::vector<double> expected = run(pluss::pCPU);
  for (const auto& gpu : gpu_places::all()) {
    const std::vector<double> got = run(gpu.platform);
    REQUIRE(got.size() == expected.size());
    for (std::size_t i = 0; i < got.size(); ++i) CHECK(got[i] == Approx(expected[i]).margin(1e-4));
  }
}

TEST_CASE("box operations refuse a zero-sized picture and mismatched counts") {
  const auto boxes = pluss::make_series({0.0f, 0.0f, 4.0f, 4.0f, 1.0f, 1.0f, 3.0f, 3.0f}).reshape({2, 4});
  const auto one = boxes.slice(0, 0, 1);
  CHECK_THROWS_AS(insight::ops::clip_boxes(boxes, 0, 5), pluss::Error);
  CHECK_THROWS_AS(insight::ops::encode_boxes(boxes, one), pluss::Error);
  CHECK_THROWS_AS(insight::ops::decode_boxes(boxes, one), pluss::Error);
}
