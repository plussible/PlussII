#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

int main() {
  // A picture whose values say where each pixel is: value = row * 64 + column. A 2 x 2 nearest resize of the window
  // then picks four pixels, and their values give their places.
  const auto where = pluss::series::arange(0, 4096, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 64, 64});
  const auto picked = [&](const insight::CropRange& range, std::uint64_t seed) {
    const auto v = insight::random::resized_crop(where, {2, 2}, range, {.mode = insight::InterpolationMode::Nearest}, seed).flatten().items<float>();
    return std::to_string(int(v[0]) / 64) + "," + std::to_string(int(v[0]) % 64) + " to " + std::to_string(int(v[3]) / 64) + "," + std::to_string(int(v[3]) % 64);
  };
  // The same area, twice as wide as tall: about 22 tall and 45 wide, so the picked rows are about 11 apart and the columns about 22.
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << "seed " << seed << ": row,column " << picked({.scale = {0.25, 0.25}, .ratio = {2.0, 2.0}}, seed) << "\n";
  }
}
