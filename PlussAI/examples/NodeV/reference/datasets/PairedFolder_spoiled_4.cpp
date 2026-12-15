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
  const auto attempt = [](const auto& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  make_pictures("clean", 1);
  std::filesystem::create_directories("bare");
  attempt([] { (void)insight::PairedFolder::spoiled("clean", {}); });
  attempt([] { (void)insight::PairedFolder::spoiled("no_such_folder", [](const pluss::Series& t) { return t; }); });
  attempt([] { (void)insight::PairedFolder::spoiled("bare", [](const pluss::Series& t) { return t; }); });
}
