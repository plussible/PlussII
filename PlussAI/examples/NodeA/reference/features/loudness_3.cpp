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
  // More channels add loudness, and the two surround channels count for more. A batch gives one value each.
  const pluss::Series one = tone(1000.0, 8000).reshape({1, 8000});
  const pluss::Series two = one.expand({2, 8000});
  const pluss::Series silence = one * 0.0;
  const pluss::Series surround = silence.unite({silence, silence, one}, 0, true);

  std::cout << "one channel " << sonic::loudness(one, 8000).item<float>() << "\n";
  std::cout << "two         " << sonic::loudness(two, 8000).item<float>() << "\n";
  std::cout << "surround    " << sonic::loudness(surround, 8000).item<float>() << "\n";
  std::cout << "batch " << shape(sonic::loudness(one.unsqueeze(0).expand({3, 1, 8000}), 8000)) << "\n";
}
