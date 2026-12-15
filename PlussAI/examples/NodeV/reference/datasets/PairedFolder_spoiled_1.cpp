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
  // The pictures below the folder are the targets; the input is the target with its values halved.
  make_pictures("clean", 2);
  const auto folder = insight::PairedFolder::spoiled("clean", [](const pluss::Series& target) { return target * 0.5f; });
  const auto sample = folder.get(0);
  std::cout << values(sample.at(0).select(3, 0).select(2, 0)) << " " << values(sample.at(1).select(3, 0).select(2, 0)) << "\n";
}
