#include <pluss/ai/insight.h>

#include <iostream>

namespace insight = pluss::ai::insight;

// A colour picture of 64 x 64 pixels: red grows to the right, blue downwards, green is half of each.
pluss::Series scene() {
  const auto ramp = pluss::series::arange(0, 64, pluss::Config{}.with_dtype(pluss::ScalarType::Float32)) * 4.0f;
  const auto share = pluss::make_series({1.0f, 0.5f, 0.0f}).reshape({3, 1, 1});
  return (ramp.reshape({1, 1, 64}) * share + ramp.reshape({1, 64, 1}) * (share * -1.0f + 1.0f)).to(pluss::ScalarType::UInt8);
}

// How far two pictures are apart: the mean absolute difference of their values.
double error_of(const pluss::Series& a, const pluss::Series& b) {
  return (a.to(pluss::ScalarType::Float32) - b.to(pluss::ScalarType::Float32)).abs().mean().item<float>();
}

int main() {
  // JPEG is lossy: even at the highest quality the values are not given back exactly.
  const auto back = insight::decode(insight::encode_jpeg(scene(), 100));
  std::cout << "same values " << back.equal(scene()) << ", mean difference " << error_of(back, scene()) << "\n";
}
