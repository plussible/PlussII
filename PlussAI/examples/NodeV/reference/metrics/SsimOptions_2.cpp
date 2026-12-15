#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  const auto truth = insight::to_dtype(scene(), pluss::ScalarType::Float32, true);
  // peak: pictures of 0 to 255 need peak 255, and give what the same pictures in 0 to 1 give with peak 1, up to rounding.
  const auto dimmed = truth * 0.9f;
  std::cout << values(insight::ssim(dimmed, truth, {.peak = 1.0})) << " " << values(insight::ssim(dimmed * 255.0f, truth * 255.0f, {.peak = 255.0})) << "\n";
}
