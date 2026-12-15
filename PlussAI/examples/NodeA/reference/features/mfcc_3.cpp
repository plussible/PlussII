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
  // Coefficients and how they change, stacked for a model.
  const pluss::Series clips = tone(440.0, 16000).reshape({2, 8000});

  const pluss::Series c = sonic::mfcc(clips, 8000, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series d = sonic::deltas(c);
  const pluss::Series all = c.unite({d, sonic::deltas(d)}, 1, true);

  std::cout << shape(c) << " -> " << shape(all) << "\n";
}
