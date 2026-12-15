#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  // Three copies of the picture with a YOLO label each: class 0, the square's centre and size as shares of the picture.
  std::filesystem::create_directories("yolo/images");
  std::filesystem::create_directories("yolo/labels");
  for (int i = 1; i <= 3; ++i) {
    insight::save("yolo/images/" + std::to_string(i) + ".png", scene());
    std::ofstream("yolo/labels/" + std::to_string(i) + ".txt") << "0 0.53125 0.5 0.3125 0.333333\n";
  }
  std::ofstream("yolo/classes.txt") << "square\n";

  // A resize moves the boxes with the picture.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {24, 32}), insight::resize(boxes, {24, 32}));
  }});
  pluss::loader::DataLoader loader(folder, {.batch_size = 3});
  insight::DetectionMetric metric;
  for (const auto& batch : loader) {
    std::cout << "pictures " << shape(batch.at(0)) << ", objects " << shape(batch.at(1)) << ", counts " << values(batch.at(2)) << "\n";
    for (const auto& truth : insight::split_objects(batch.at(1), batch.at(2))) {
      // Pretend the detector found exactly the true boxes, each with a score of 0.9.
      metric.add({truth.boxes, truth.labels, pluss::series::full({truth.labels.size(0)}, 0.9, pluss::ScalarType::Float32)}, truth);
      std::cout << "box " << values(truth.boxes) << "\n";
    }
  }
  std::cout << "map " << metric.compute().map << "\n";
}
