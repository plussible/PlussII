// Writes pictures and the boxes of their objects to disk in the YOLO layout, to stand in for your own: 64x64 gray
// pictures with noise holding one to three objects, none overlapping, each a filled square or a hollow one.
#pragma once

#include <pluss/ai/insight.h>
#include <pluss/pluss.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace boxed {

inline void write(const std::filesystem::path& folder, std::int64_t count, unsigned seed) {
  constexpr std::int64_t side = 64;
  std::filesystem::create_directories(folder / "images");
  std::filesystem::create_directories(folder / "labels");
  std::ofstream(folder / "classes.txt") << "filled\nhollow\n";
  std::mt19937 random(seed);
  std::uniform_int_distribution<int> noise(0, 60);
  const auto pick = [&](std::int64_t low, std::int64_t high) {
    return std::uniform_int_distribution<std::int64_t>(low, high)(random);
  };

  for (std::int64_t i = 0; i < count; ++i) {
    std::vector<std::int64_t> pixels(side * side);
    for (auto& pixel : pixels) pixel = noise(random);
    std::ofstream labels(folder / "labels" / (std::to_string(i) + ".txt"));
    std::vector<std::array<std::int64_t, 3>> placed;  // top, left, size
    const std::int64_t wanted = pick(1, 3);
    while (static_cast<std::int64_t>(placed.size()) < wanted) {
      const std::int64_t size = pick(12, 22), top = pick(0, side - size), left = pick(0, side - size);
      bool clear = true;
      for (const auto& [y, x, other] : placed) {
        if (top < y + other + 2 && y < top + size + 2 && left < x + other + 2 && x < left + size + 2) clear = false;
      }
      if (!clear) continue;
      placed.push_back({top, left, size});
      const std::int64_t kind = pick(0, 1);
      for (std::int64_t y = 0; y < size; ++y) {
        for (std::int64_t x = 0; x < size; ++x) {
          const bool edge = y < 3 || x < 3 || y >= size - 3 || x >= size - 3;
          if (kind == 0 || edge) pixels[(top + y) * side + left + x] = 180 + noise(random);
        }
      }
      // class, centre and size, as shares of the picture
      const auto share = [](std::int64_t twice) { return static_cast<double>(twice) / (2.0 * side); };
      labels << kind << ' ' << share(2 * left + size) << ' ' << share(2 * top + size) << ' ' << share(2 * size) << ' '
             << share(2 * size) << '\n';
    }
    pluss::ai::insight::save((folder / "images" / (std::to_string(i) + ".png")).string(),
                            pluss::make_series(pixels, {1, side, side}).to(pluss::ScalarType::UInt8));
  }
}

}  // namespace boxed
