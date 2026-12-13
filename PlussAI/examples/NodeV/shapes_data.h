// Writes a small image dataset to disk, one subfolder per class, to stand in for your own pictures: 24x24 gray frames
// with noise, holding a bar lying across, a bar standing up or a square, anywhere.
#pragma once

#include <pluss/ai/insight.h>
#include <pluss/pluss.h>

#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace shapes {

inline void write(const std::filesystem::path& folder, std::int64_t count, unsigned seed) {
  constexpr std::int64_t side = 24;
  const char* names[] = {"across", "down", "square"};
  const std::int64_t heights[] = {3, 13, 8};
  const std::int64_t widths[] = {13, 3, 8};
  for (const char* name : names) std::filesystem::create_directories(folder / name);

  std::mt19937 random(seed);
  std::uniform_int_distribution<int> noise(0, 60);
  for (std::int64_t i = 0; i < count; ++i) {
    const std::int64_t kind = i % 3;
    const std::int64_t top = std::uniform_int_distribution<std::int64_t>(0, side - heights[kind])(random);
    const std::int64_t left = std::uniform_int_distribution<std::int64_t>(0, side - widths[kind])(random);
    std::vector<std::int64_t> pixels(side * side);
    for (std::int64_t y = 0; y < side; ++y) {
      for (std::int64_t x = 0; x < side; ++x) {
        const bool inside = y >= top && y < top + heights[kind] && x >= left && x < left + widths[kind];
        pixels[y * side + x] = noise(random) + (inside ? 180 : 0);
      }
    }
    pluss::ai::insight::save((folder / names[kind] / (std::to_string(i) + ".png")).string(),
                            pluss::make_series(pixels, {1, side, side}).to(pluss::ScalarType::UInt8));
  }
}

}  // namespace shapes
