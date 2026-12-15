#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // Two inputs and their targets of the same names.
  make_pictures("pairs/inputs", 2);
  make_pictures("pairs/targets", 2, 1, 80.0);
  // The target is picture 2 as it was written (80 * 2 = 160 of 255); the input is 80 of 255.
  const auto sample = insight::PairedFolder("pairs").get(1);
  std::cout << values(sample.at(0).select(3, 0).select(2, 0)) << " " << values(sample.at(1).select(3, 0).select(2, 0)) << "\n";
}
