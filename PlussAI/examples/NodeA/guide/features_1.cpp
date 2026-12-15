#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>
#include <utility>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

std::string shape(const pluss::Series& x) { return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]"; }

int main() {
  // Two sounds to tell apart: a low hum and a high whistle.
  const pluss::Series hum = tone(200.0, 8000, 8000), whistle = tone(2500.0, 8000, 8000);

  for (const auto& [name, wave] : {std::pair{"hum", hum}, std::pair{"whistle", whistle}}) {
    const pluss::Series power = sonic::spectrogram(wave, {.n_fft = 256});
    const auto bin = power.mean(-1).argmax().item<std::int64_t>();
    std::cout << name << " " << shape(power) << " strongest near " << bin * 8000.0 / 256 << " Hz\n";
  }
}
