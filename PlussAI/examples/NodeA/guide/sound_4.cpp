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
  // Pitfall: saving a signal that goes past -1..1 as 16-bit integers flattens its peaks.
  const pluss::Series loud = sonic::gain(tone(440.0, 8000, 8000), 12.0).reshape({1, 8000});

  sonic::save("loud.wav", loud, 8000, sonic::Encoding::Pcm16);
  const float kept = sonic::load("loud.wav").waveform.abs().max().item<float>();

  std::cout << "height before " << loud.abs().max().item<float>() << ", in the file " << kept << "\n";

  sonic::save("float.wav", loud, 8000);  // a floating signal is written as floats unless you say otherwise
  std::cout << "as Float32 " << sonic::load("float.wav").waveform.abs().max().item<float>() << "\n";
}
