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

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

// How far two pictures are apart: the mean absolute difference of their values.
double error_of(const pluss::Series& a, const pluss::Series& b) {
  return (a.to(pluss::ScalarType::Float32) - b.to(pluss::ScalarType::Float32)).abs().mean().item<float>();
}

int main() {
  // More than 256 colours: the nearest of 256 chosen ones is stored, so values change a little.
  const auto back = insight::decode(insight::encode_gif(scene()));
  std::cout << shape(back) << ", same values " << back.equal(scene()) << ", mean difference " << error_of(back, scene()) << "\n";
}
