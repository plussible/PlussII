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
  // Two classes of pictures: cat has 1.png and 2.png, dog has 3.png.
  make_pictures("photos/cat", 2);
  make_pictures("photos/dog", 1, 3);
  std::filesystem::create_directories("empty/nothing");
  std::filesystem::create_directories("flat");
  attempt([] { const insight::ImageFolder folder("no_such_folder"); });
  attempt([] { const insight::ImageFolder folder("empty"); });
  attempt([] { const insight::ImageFolder folder("flat"); });
}
