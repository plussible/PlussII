#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <utility>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

int main() {
  // Down to 4000 samples a second nothing above 2000 Hz can be kept, so a 3000 Hz tone is removed.
  const pluss::Series low = tone(500.0, 8000);
  const pluss::Series high = tone(3000.0, 8000);

  for (const auto& [name, wave] : {std::pair{"500 Hz", low}, std::pair{"3000 Hz", high}}) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000);
    std::cout << name << " largest sample " << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
