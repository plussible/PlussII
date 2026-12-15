#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Faint noise, the same on every run.
pluss::Series quiet(std::int64_t samples) {
  return pluss::series::randn({samples}, pluss::ScalarType::Float32, 3) * 0.001;
}

int main() {
  const pluss::Series clean = tone(440.0, 8000), noise = quiet(8000);

  for (const double snr_db : {20.0, 0.0}) {
    const pluss::Series noisy = sonic::add_noise(clean, noise, snr_db);
    std::cout << "asked " << snr_db << " dB, got " << sonic::snr(noisy, clean).item<float>() << " dB\n";
  }
}
