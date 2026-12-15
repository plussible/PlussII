#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Fewer numbers per frame: cepstral coefficients, with how they change.
  const pluss::Series wave = tone(200.0, 4000, 8000).unite({tone(2500.0, 4000, 8000)}, 0, true);

  const pluss::Series c = sonic::mfcc(wave, 8000, {.n_mfcc = 13}, {.n_fft = 256}, {.n_mels = 32});
  const pluss::Series moves = sonic::deltas(c);
  const pluss::Series all = c.unite({moves}, 0, true);

  std::cout << "coefficients " << shape(c) << ", with deltas " << shape(all) << "\n";
  // the change is concentrated where the sound changes
  const auto frame = moves.abs().sum(0).argmax().item<std::int64_t>();
  std::cout << "largest change at " << frame * 128 / 8000.0 << " s\n";
}
