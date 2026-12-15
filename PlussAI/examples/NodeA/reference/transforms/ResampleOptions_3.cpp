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

int main() {
  // A lower rolloff starts cutting earlier, which also lowers high tones that could have been kept.
  const pluss::Series wave = tone(1800.0, 8000);
  for (const double rolloff : {0.99, 0.9, 0.8}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, {.rolloff = rolloff});
    std::cout << "rolloff " << rolloff << ": largest sample " << out.slice(-1, 100, 3900).abs().max().item<float>()
              << "\n";
  }
}
