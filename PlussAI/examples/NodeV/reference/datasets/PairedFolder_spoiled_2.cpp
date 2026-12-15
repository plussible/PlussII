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
  // Noise is made fresh each time a sample is read, so reading twice gives two different inputs from one target.
  make_pictures("clean", 1);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target + pluss::series::randn(target.sizes()) * 0.1f; });
  pluss::rng_seed(3);
  std::cout << folder.get(0).at(0).equal(folder.get(0).at(0)) << " " << folder.get(0).at(1).equal(folder.get(0).at(1)) << "\n";
}
