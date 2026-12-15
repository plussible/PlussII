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
  // The bands of the estimate, against the bands given.
  const pluss::Series mel = sonic::mel_spectrogram(tone(700.0, 4000), 8000, {.n_fft = 256}, {.n_mels = 40});
  const pluss::Series linear = sonic::inverse_mel(mel, 129, 8000, {.n_mels = 40});
  const pluss::Series bank = sonic::mel_filters(129, 8000, {.n_mels = 40});
  const pluss::Series again = bank.transpose(0, 1).matmul(linear);

  std::cout << "share of difference " << ((again - mel).abs().sum() / mel.sum()).item<float>() << "\n";
}
