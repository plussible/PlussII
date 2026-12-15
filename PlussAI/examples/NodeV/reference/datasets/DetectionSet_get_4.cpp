#include <pluss/ai/insight.h>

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

int main() {
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  // Three pictures with YOLO labels.
  make_yolo("yolo");
  const insight::DetectionFolder folder("yolo");
  attempt([&] { (void)folder.get(3); });
  const insight::DetectionFolder adding("yolo", {.transform = [](const pluss::Series& picture, const insight::Boxes& boxes) {
    return std::make_pair(picture, insight::Boxes{pluss::series::zeros({0, 4}, pluss::ScalarType::Float32), boxes.height, boxes.width});
  }});
  attempt([&] { (void)adding.get(0); });
}
