#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // An echo a quarter of a second later, applied to a batch with one response.
  const pluss::Series clips = tone(440.0, 8000).reshape({2, 4000});
  const pluss::Series direct = pluss::make_series({1.0f}), gap = pluss::series::zeros({1999});
  const pluss::Series response = direct.unite({gap, direct * 0.5f}, 0, true);

  const pluss::Series echoed = sonic::fft_convolve(clips, response);

  std::cout << shape(clips) << " with " << response.size(-1) << " taps -> " << shape(echoed) << "\n";
}
