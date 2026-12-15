#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// Two pixels of three channels, as [3, 1, 2]: an orange (200, 90, 40) and a blue (30, 20, 230).
pluss::Series pixels() {
  return pluss::make_series({200, 30, 90, 20, 40, 230}).reshape({3, 1, 2}).to(pluss::ScalarType::UInt8);
}

int main() {
  // The same seed gives the same result, so a picture can be repeated exactly.
  const insight::Jitter jitter{.brightness = 0.4, .contrast = 0.4};
  const auto a = insight::random::color_jitter(pixels(), jitter, 11);
  const auto b = insight::random::color_jitter(pixels(), jitter, 11);
  std::cout << a.equal(b) << "\n";
}
