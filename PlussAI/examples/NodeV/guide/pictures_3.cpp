#include <pluss/ai/insight.h>
#include <pluss/tils.h>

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

// The shape as text, e.g. [3, 48, 64].
std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Bring pictures of any size to the one a model takes: shorter side to 32, then the middle 32 x 32.
  const auto image = scene();
  const auto shorter = insight::resize(image, 32);
  const auto square = insight::center_crop(shorter, {32, 32});
  std::cout << shape(image) << " -> " << shape(shorter) << " -> " << shape(square) << "\n";

  // Give the size outright when the shape does not matter.
  std::cout << shape(insight::resize(image, {24, 24})) << "\n";

  // Pad to make room, mirror, and turn.
  std::cout << shape(insight::pad(image, {4, 4, 4, 4})) << "\n";
  std::cout << "mirrored twice is the picture: " << std::boolalpha << insight::hflip(insight::hflip(image)).equal(image) << "\n";
  std::cout << shape(insight::rotate(image, 90.0)) << " " << shape(insight::rotate(image, 90.0, {.expand = true})) << "\n";
}
