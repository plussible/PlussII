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
  const auto image = scene();
  const auto mean = [](const pluss::Series& x) { return x.to(pluss::ScalarType::Float32).mean().item<float>(); };

  // One channel, or three equal channels for a model that wants colour input.
  std::cout << shape(insight::grayscale(image)) << " " << shape(insight::grayscale(image, 3)) << "\n";

  // A factor of 1 changes nothing; below 1 darkens, above 1 brightens.
  for (const double factor : {0.5, 1.0, 1.5}) std::cout << "brightness " << factor << ": mean " << mean(insight::adjust_brightness(image, factor)) << "\n";

  // Saturation 0 is grey.
  const auto grey = insight::adjust_saturation(image, 0.0);
  std::cout << "saturation 0 leaves equal channels: " << std::boolalpha << grey.select(0, 0).equal(grey.select(0, 1)) << "\n";
}
