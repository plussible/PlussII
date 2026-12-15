#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // The four adjustments are applied in a random order, so the result can differ from one fixed order.
  const insight::Jitter jitter{.brightness = 0.5, .contrast = 0.5, .saturation = 0.5, .hue = 0.0};
  std::cout << values(insight::random::color_jitter(pixels(), jitter, 21)) << "\n";
  const auto chain = insight::adjust_saturation(insight::adjust_contrast(insight::adjust_brightness(pixels(), 1.3), 1.3), 1.3);
  std::cout << values(chain) << "\n";
}
