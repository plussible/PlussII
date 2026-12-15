#include <pluss/ai/insight.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace insight = pluss::ai::insight;

// A small colour picture of 4 x 6 pixels: a ramp in each of three channels.
pluss::Series picture() {
  const auto at = pluss::series::arange(0, 72, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * 3.0f).reshape({3, 4, 6}).to(pluss::ScalarType::UInt8);
}

// The shape as text, e.g. [3, 64, 64].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // An animated GIF gives one picture per frame: [frames, channels, height, width].
  const auto frames = pluss::series::full({3, 1, 4, 6}, 0.0, pluss::ScalarType::UInt8) + picture().slice(0, 0, 1).unsqueeze(0);
  const auto back = insight::decode(insight::encode_gif(frames.contiguous(), 40));
  std::cout << shape(back) << "\n";
}
