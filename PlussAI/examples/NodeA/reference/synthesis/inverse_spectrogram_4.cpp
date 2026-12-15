#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <optional>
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
  // Padding and scaling are undone by passing the same options.
  const pluss::Series batch = tone(440.0, 8000).reshape({2, 4000});
  const sonic::SpectrogramOptions frames{.n_fft = 256, .pad = 100, .power = std::nullopt,
                                         .normalize = sonic::Normalize::Window};
  const pluss::Series back = sonic::inverse_spectrogram(sonic::spectrogram(batch, frames), frames, 4000);
  std::cout << shape(back) << " " << ((back - batch).abs().max().item<float>() < 1e-5f) << "\n";
}
