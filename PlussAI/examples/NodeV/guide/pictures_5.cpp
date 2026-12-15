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

// The values as text, in one line.
std::string values(const pluss::Series& x) { return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " "); }

int main() {
  const auto image = scene();

  // A picture converted without scale keeps its numbers: 0 to 255, not 0 to 1.
  std::cout << "no scale: up to " << values(insight::to_dtype(image, pluss::ScalarType::Float32).max())
            << ", scale: up to " << values(insight::to_dtype(image, pluss::ScalarType::Float32, true).max()) << "\n";

  // A class mask resized with the default Bilinear mode invents classes between the real ones.
  const auto mask = pluss::make_series({0, 0, 2, 2, 0, 0, 2, 2}).reshape({1, 2, 4}).to(pluss::ScalarType::UInt8);
  std::cout << "bilinear: " << values(insight::resize(mask, {2, 7})) << "\n";
  std::cout << "nearest:  " << values(insight::resize(mask, {2, 7}, {.mode = insight::InterpolationMode::Nearest})) << "\n";

  // Reflecting more pixels than the picture holds is refused.
  try {
    (void)insight::pad(image, {70, 0, 0, 0}, insight::PadMode::Reflect);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
