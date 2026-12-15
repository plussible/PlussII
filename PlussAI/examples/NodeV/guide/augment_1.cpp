#include <pluss/ai/insight.h>

#include <cstdint>
#include <iostream>
#include <string>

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
  // A picture whose values say where each pixel is, so that a crop shows where it came from.
  const auto where = pluss::series::arange(0, 48 * 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)).reshape({1, 48, 64});

  // A random crop of 16 x 24: the number at its top left corner is row * 64 + column.
  const auto origin = [&](std::uint64_t seed) {
    const auto corner = static_cast<int>(insight::random::crop(where, {16, 24}, seed).flatten().items<float>()[0]);
    return std::to_string(corner / 64) + "," + std::to_string(corner % 64);
  };
  std::cout << "seeds 1 2 3 1: " << origin(1) << " " << origin(2) << " " << origin(3) << " " << origin(1) << "\n";

  // With no seed of its own, a call takes the next draw of pluss's sequence, which one call of rng_seed fixes for the program.
  pluss::rng_seed(11);
  const auto first = origin(0) + " " + origin(0);
  pluss::rng_seed(11);
  const auto again = origin(0) + " " + origin(0);
  std::cout << first << " | " << again << " | repeatable: " << std::boolalpha << (first == again) << "\n";
}
