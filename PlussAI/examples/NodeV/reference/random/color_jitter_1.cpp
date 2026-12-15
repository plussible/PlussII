#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <cstdint>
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
  // Different draws for different seeds.
  for (const std::uint64_t seed : {1, 2, 3}) {
    std::cout << values(insight::random::color_jitter(pixels(), {.brightness = 0.4, .contrast = 0.4, .saturation = 0.4, .hue = 0.1}, seed)) << "\n";
  }
}
