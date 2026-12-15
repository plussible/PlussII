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
  // One recording, several training examples: room echo, noise, level.
  pluss::rng_seed(17);
  const pluss::Series clean = tone(440.0, 8000, 8000);
  const pluss::Series echo = pluss::make_series({1.0f}).unite({pluss::series::zeros({799}), pluss::make_series({0.4f})}, 0, true);
  const pluss::Series noise = pluss::series::randn({8000}, pluss::ScalarType::Float32);

  const pluss::Series room = sonic::fft_convolve(clean, echo).slice(0, 0, 8000);
  const pluss::Series noisy = sonic::add_noise(room, noise, 15.0);
  const pluss::Series soft = sonic::gain(noisy, -6.0);
  const pluss::Series ready = sonic::fade(soft, {.in_samples = 80, .out_samples = 80});

  std::cout << "noise ratio " << sonic::snr(noisy, room).item<float>() << " dB\n";
  std::cout << "height " << noisy.abs().max().item<float>() << " -> " << soft.abs().max().item<float>() << "\n";
  std::cout << shape(ready) << " ready\n";
}
