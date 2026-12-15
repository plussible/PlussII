#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <cmath>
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
  const pluss::Series note = tone(440.0, 16000, 16000) + tone(50.0, 16000, 16000) * 0.6f;

  // Clean it: one channel, hum removed, then bring it to the rate a model wants.
  const pluss::Series mono = note.reshape({1, 16000});
  const pluss::Series cleaned = sonic::highpass(mono, 16000, 150.0);
  const pluss::Series smaller = sonic::resample(cleaned, 16000, 8000);

  // How far the note stands above the hum, read from the two places in the spectrum.
  const auto above_hum = [](const pluss::Series& x) {
    const pluss::Series power = sonic::spectrogram(x.flatten(), {.n_fft = 4096}).mean(-1);
    const float hum = power.slice(0, 0, 30).max().item<float>();    // below 117 Hz
    const float note = power.slice(0, 100, 130).max().item<float>();  // around 440 Hz
    return 10.0f * std::log10(note / hum);
  };
  std::cout << "before " << above_hum(mono) << " dB, after " << above_hum(cleaned) << " dB\n";
  std::cout << shape(cleaned) << " -> " << shape(smaller) << "\n";

  sonic::save("clean.wav", smaller, 8000);
  std::cout << sonic::info("clean.wav").sample_rate << " Hz written\n";
}
