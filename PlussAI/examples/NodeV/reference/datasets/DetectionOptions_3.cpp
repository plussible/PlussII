#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

namespace insight = pluss::ai::insight;

// Writes `count` PNG pictures of 4 x 6, 1.png, 2.png, ... into `folder`: picture k is flat grey, `step` * k in each channel (40 * k unless said otherwise).
void make_pictures(const std::string& folder, int count, int first = 1, double step = 40.0) {
  std::filesystem::create_directories(folder);
  for (int k = first; k < first + count; ++k) {
    insight::save(folder + "/" + std::to_string(k) + ".png", pluss::series::full({3, 4, 6}, step * k, pluss::ScalarType::UInt8));
  }
}

// Three pictures with YOLO labels: 1 has a cat in the middle, 2 has a dog on the left and a cat on the right, 3 has no label file.
void make_yolo(const std::string& root) {
  make_pictures(root + "/images", 3);
  std::filesystem::create_directories(root + "/labels");
  std::ofstream(root + "/labels/1.txt") << "0 0.5 0.5 0.5 0.5\n";
  std::ofstream(root + "/labels/2.txt") << "1 0.25 0.5 0.5 1.0\n0 0.75 0.5 0.5 1.0\n";
  std::ofstream(root + "/classes.txt") << "cat\ndog\n";
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  // transform takes the picture and its boxes together: here a resize to 8 x 12, which moves the boxes with it.
  const insight::DetectionFolder folder("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(insight::resize(picture, {8, 12}), insight::resize(boxes, {8, 12}));
  }});
  const auto sample = folder.get(0);
  std::cout << shape(sample.at(0)) << "\n" << values(sample.at(1)) << "\n";
}
