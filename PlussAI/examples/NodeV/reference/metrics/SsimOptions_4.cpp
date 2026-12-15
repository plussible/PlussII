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
  // k1 and k2 keep the ratios steady where a window is nearly flat, so they matter most there.
  const auto flat = pluss::series::full({1, 16, 16}, 0.5, pluss::ScalarType::Float32);
  const auto lower = pluss::series::full({1, 16, 16}, 0.4, pluss::ScalarType::Float32);
  std::cout << values(insight::ssim(lower, flat)) << " " << values(insight::ssim(lower, flat, {.k1 = 0.1, .k2 = 0.1})) << "\n";
}
