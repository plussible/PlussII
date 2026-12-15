#include <pluss/ai/insight.h>

#include <filesystem>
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

int main() {
  // The order is sorted, not the order they were made in.
  make_pictures("photos/zebra", 1);
  make_pictures("photos/ant", 1, 2);
  make_pictures("photos/moth", 1, 3);
  const insight::ImageFolder listed("photos");
  for (const auto& name : listed.classes()) std::cout << name << " ";
  std::cout << "\n";
}
