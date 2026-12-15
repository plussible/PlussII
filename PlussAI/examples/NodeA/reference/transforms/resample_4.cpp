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
  // The options trade sharpness for work: a wider filter and a lower cut-off.
  const pluss::Series wave = tone(1900.0, 8000);
  const sonic::ResampleOptions choices[] = {{}, {.filter_width = 32}, {.rolloff = 0.9}};

  for (const auto& options : choices) {
    const pluss::Series out = sonic::resample(wave, 8000, 4000, options);
    std::cout << "width " << options.filter_width << " rolloff " << options.rolloff << ": largest sample "
              << out.slice(-1, 100, 3900).abs().max().item<float>() << "\n";
  }
}
