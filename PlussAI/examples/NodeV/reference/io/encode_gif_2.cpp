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
  // An animation: [frames, channels, height, width]. delay is how long each frame shows, in milliseconds.
  const auto still = picture().slice(0, 0, 1).unsqueeze(0);
  const auto frames = pluss::series::zeros({4, 1, 4, 6}, pluss::ScalarType::UInt8) + still;
  for (const int delay : {50, 100}) {
    const auto file = insight::encode_gif(frames.contiguous(), delay);
    std::cout << "delay " << delay << " ms: " << shape(insight::decode(file)) << "\n";
  }
  std::cout << "a different delay changes the file: " << !insight::encode_gif(frames.contiguous(), 50).equal(insight::encode_gif(frames.contiguous(), 100)) << "\n";
}
