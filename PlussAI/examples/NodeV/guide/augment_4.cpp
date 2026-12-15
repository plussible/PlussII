#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 48 x 64: a grey gradient with a red square in the middle (columns 24 to 44, rows 16 to 32).
pluss::Series scene() {
  const pluss::Config f32 = pluss::Config{}.with_dtype(pluss::ScalarType::Float32);
  const auto rows = pluss::series::arange(0, 48, f32).reshape({1, 48, 1});
  const auto cols = pluss::series::arange(0, 64, f32).reshape({1, 1, 64});
  const auto ground = ((rows * 2.0f + cols) * 0.6f).expand({3, 48, 64});
  const auto inside = rows.ge(16.0).logical_and(rows.lt(32.0)).logical_and(cols.ge(24.0)).logical_and(cols.lt(44.0)).to(pluss::ScalarType::Float32);
  const auto red = pluss::make_series({255.0f, 0.0f, 0.0f}).reshape({3, 1, 1});
  return (ground * (inside * -1.0f + 1.0f) + red * inside).to(pluss::ScalarType::UInt8);
}

int main() {
  // A picture and its class mask must be cropped alike. Two calls with the default seed draw two different windows.
  const auto where = pluss::series::arange(0, 48 * 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 48, 64});
  const auto same_window = [&](std::uint64_t seed_image, std::uint64_t seed_mask) {
    const auto a = insight::random::crop(where, {16, 24}, seed_image);
    const auto b = insight::random::crop(where, {16, 24}, seed_mask);
    return a.equal(b);
  };
  pluss::rng_seed(5);
  int agree = 0;
  for (int i = 0; i < 20; ++i) agree += same_window(0, 0);
  std::cout << "default seeds agree " << agree << " of 20\n";
  int fixed = 0;
  for (std::uint64_t i = 1; i <= 20; ++i) fixed += same_window(i, i);
  std::cout << "one seed for both agrees " << fixed << " of 20\n";
}
