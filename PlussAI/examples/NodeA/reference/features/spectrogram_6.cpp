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
  const pluss::Series batch = tone(1000.0, 16000).reshape({2, 1, 8000});
  std::cout << shape(sonic::spectrogram(batch)) << "\n";

  const auto attempt = [](const pluss::Series& x, const sonic::SpectrogramOptions& o) {
    try {
      sonic::spectrogram(x, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(batch, {.n_fft = 256, .win_length = 400});
  attempt(batch, {.pad = -1});
  attempt(batch.to(pluss::ScalarType::Int16), {});
}
