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
  // Each quality alone, on the same picture and seed.
  const auto base = values(pixels());
  std::cout << "none        " << values(insight::random::color_jitter(pixels(), {}, 3)) << "\n";
  std::cout << "brightness  " << values(insight::random::color_jitter(pixels(), {.brightness = 0.5}, 3)) << "\n";
  std::cout << "contrast    " << values(insight::random::color_jitter(pixels(), {.contrast = 0.5}, 3)) << "\n";
  std::cout << "saturation  " << values(insight::random::color_jitter(pixels(), {.saturation = 0.5}, 3)) << "\n";
  std::cout << "hue         " << values(insight::random::color_jitter(pixels(), {.hue = 0.2}, 3)) << "\n";
}
