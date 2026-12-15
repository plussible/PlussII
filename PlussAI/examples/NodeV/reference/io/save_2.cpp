#include <pluss/ai/insight.h>

#include <filesystem>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

int main() {
  // quality applies to JPEG and WebP; PNG, GIF and TIFF ignore it.
  insight::save("low.jpg", scene(), 10);
  insight::save("high.jpg", scene(), 95);
  insight::save("low.png", scene(), 10);
  insight::save("high.png", scene(), 95);
  std::cout << "jpg " << std::filesystem::file_size("low.jpg") << " < " << std::filesystem::file_size("high.jpg") << "\n";
  std::cout << "png " << std::filesystem::file_size("low.png") << " = " << std::filesystem::file_size("high.png") << "\n";
}
