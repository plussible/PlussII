#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Writes `count` PNG pictures of 4 x 6, 1.png, 2.png, ... into `folder`: picture k is flat grey, `step` * k in each channel (40 * k unless said otherwise).
void make_pictures(const std::string& folder, int count, int first = 1, double step = 40.0) {
  std::filesystem::create_directories(folder);
  for (int k = first; k < first + count; ++k) {
    insight::save(folder + "/" + std::to_string(k) + ".png", pluss::series::full({3, 4, 6}, step * k, pluss::ScalarType::UInt8));
  }
}

// Two pictures and a COCO file: categories dog (id 3) and cat (id 7); picture 10 has a cat, picture 20 a dog and a crowd.
void make_coco(const std::string& root) {
  make_pictures(root + "/images", 2);
  std::ofstream(root + "/annotations.json") << R"({
  "images": [{"id": 10, "file_name": "1.png"}, {"id": 20, "file_name": "2.png"}],
  "categories": [{"id": 7, "name": "cat"}, {"id": 3, "name": "dog"}],
  "annotations": [
    {"image_id": 10, "category_id": 7, "bbox": [1, 1, 3, 2], "iscrowd": 0},
    {"image_id": 20, "category_id": 3, "bbox": [0, 0, 2, 2], "iscrowd": 0},
    {"image_id": 20, "category_id": 3, "bbox": [0, 0, 6, 4], "iscrowd": 1}
  ]
})";
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two pictures and a COCO annotation file.
  make_coco("coco");
  // COCO writes boxes as x, y, width, height; they come as corners in pixels. Picture 1 has a cat at (1, 1), 3 wide and 2 tall.
  const insight::CocoDetection folder("coco/images", "coco/annotations.json");
  const auto objects = folder.objects(0);
  std::cout << values(objects.boxes) << " class " << values(objects.labels) << " = " << folder.classes()[objects.labels.items<std::int64_t>()[0]] << "\n";
}
