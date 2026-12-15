#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// Three decimals, so that the rounding noise of a transform does not show.
pluss::Series rounded(const pluss::Series& x) { return (x * 1000.0f).round() / 1000.0f + 0.0f; }

int main() {
  const pluss::Series wave = pluss::series::ones({5});
  const auto in = [&](sonic::FadeShape shape) { return values(rounded(sonic::fade(wave, {.in_samples = 5, .shape = shape}))); };

  std::cout << "Linear      " << in(sonic::FadeShape::Linear) << "\n";
  std::cout << "Exponential " << in(sonic::FadeShape::Exponential) << "\n";
  std::cout << "Logarithmic " << in(sonic::FadeShape::Logarithmic) << "\n";
  std::cout << "QuarterSine " << in(sonic::FadeShape::QuarterSine) << "\n";
  std::cout << "HalfSine    " << in(sonic::FadeShape::HalfSine) << "\n";
}
