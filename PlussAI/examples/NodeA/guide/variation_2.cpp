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
  // Hiding parts of the features, a different part for each clip of a batch.
  const pluss::Series clips = tone(440.0, 16000, 8000).reshape({2, 8000});
  const pluss::Series mel = sonic::mel_spectrogram(clips, 8000, {.n_fft = 256}, {.n_mels = 32});

  const pluss::Series hidden = sonic::mask_time(
      sonic::mask_frequency(mel, {.max_width = 8, .value = -1.0, .each = true, .seed = 3}),
      {.max_width = 20, .value = -1.0, .each = true, .seed = 4});

  for (std::int64_t i = 0; i < 2; ++i) {
    const auto cells = (hidden.select(0, i) == -1.0f).sum().item<std::int64_t>();
    std::cout << "clip " << i << ": " << cells << " of " << hidden.select(0, i).numel() << " cells hidden\n";
  }
}
