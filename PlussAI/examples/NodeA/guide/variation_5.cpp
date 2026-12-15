#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at `rate` samples a second.
pluss::Series tone(double hertz, std::int64_t samples, std::int64_t rate) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / static_cast<double>(rate))).sin() * 0.5;
}

int main() {
  // Pitfall: reading a small `snr_db` as little noise. It is the other way round.
  const pluss::Series clean = tone(440.0, 8000, 8000);
  const pluss::Series noise = pluss::series::randn({8000}, pluss::ScalarType::Float32, 3);

  // decibels are a ratio, so a small number means much noise
  for (const double snr_db : {40.0, 10.0, -5.0}) {
    const pluss::Series noisy = sonic::add_noise(clean, noise, snr_db);
    std::cout << snr_db << " dB: noise height " << (noisy - clean).abs().max().item<float>() << "\n";
  }
}
