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
  // From mel bands back to something to listen to.
  const pluss::Series wave = tone(440.0, 8000, 8000);
  const sonic::SpectrogramOptions frames{.n_fft = 512, .power = 1.0};
  const sonic::MelOptions bands{.n_mels = 64};

  const pluss::Series mel = sonic::mel_spectrogram(wave, 8000, frames, bands);
  const pluss::Series linear = sonic::inverse_mel(mel, 257, 8000, bands);
  const pluss::Series rebuilt = sonic::griffin_lim(linear, frames, {.iterations = 64, .seed = 5, .length = 8000});

  const auto bin = sonic::spectrogram(rebuilt, {.n_fft = 4096}).mean(-1).argmax().item<std::int64_t>();
  std::cout << shape(mel) << " -> " << shape(linear) << " -> " << shape(rebuilt) << "\n";
  std::cout << "strongest frequency " << bin * 8000.0 / 4096 << " Hz\n";
  sonic::save("rebuilt.wav", rebuilt.reshape({1, 8000}), 8000);
}
