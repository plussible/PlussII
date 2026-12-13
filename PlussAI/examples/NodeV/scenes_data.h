// Writes pictures and their masks to disk, to stand in for your own: 48x48 gray scenes with noise, holding two squares
// (class 1) and a bar (class 2) on a background (class 0), none touching another. The bar is as bright as the squares,
// so shape tells them apart.
#pragma once

#include <pluss/ai/insight.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace scenes {

inline void write(const std::filesystem::path& folder, std::int64_t count, unsigned seed) {
  constexpr std::int64_t side = 48;
  std::filesystem::create_directories(folder / "images");
  std::filesystem::create_directories(folder / "masks");
  std::mt19937 random(seed);
  std::uniform_int_distribution<int> noise(0, 60);
  const auto pick = [&](std::int64_t high) { return std::uniform_int_distribution<std::int64_t>(0, high)(random); };

  for (std::int64_t i = 0; i < count; ++i) {
    std::vector<std::int64_t> pixels(side * side);
    std::vector<std::int64_t> classes(side * side, 0);
    for (auto& pixel : pixels) pixel = noise(random);
    // A place is free when no object is there or next to it.
    const auto free = [&](std::int64_t top, std::int64_t left, std::int64_t height, std::int64_t width) {
      for (std::int64_t y = std::max<std::int64_t>(top - 1, 0); y < std::min(top + height + 1, side); ++y) {
        for (std::int64_t x = std::max<std::int64_t>(left - 1, 0); x < std::min(left + width + 1, side); ++x) {
          if (classes[y * side + x] != 0) return false;
        }
      }
      return true;
    };
    const auto paint = [&](std::int64_t height, std::int64_t width, std::int64_t kind) {
      std::int64_t top = 0, left = 0;
      do {
        top = pick(side - height);
        left = pick(side - width);
      } while (!free(top, left, height, width));
      for (std::int64_t y = top; y < top + height; ++y) {
        for (std::int64_t x = left; x < left + width; ++x) {
          pixels[y * side + x] = 180 + noise(random);
          classes[y * side + x] = kind;
        }
      }
    };
    paint(9, 9, 1);
    paint(9, 9, 1);
    paint(3, 15, 2);
    const auto file = std::to_string(i) + ".png";
    const auto save = [&](const char* sub, const std::vector<std::int64_t>& values) {
      pluss::ai::insight::save((folder / sub / file).string(),
                              pluss::make_series(values, {1, side, side}).to(pluss::ScalarType::UInt8));
    };
    save("images", pixels);
    save("masks", classes);
  }
}

}  // namespace scenes
