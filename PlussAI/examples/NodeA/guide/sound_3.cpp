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
  // Speed changes pitch and length together; the other two change one and keep the other.
  const pluss::Series note = tone(440.0, 8000, 8000).reshape({1, 8000});

  const pluss::Series faster = sonic::speed(note, 8000, 1.25);
  const pluss::Series higher = sonic::pitch_shift(note, 8000, 4.0);

  const auto hertz = [](const pluss::Series& x) {
    const pluss::Series spectrum = sonic::spectrogram(x, {.n_fft = 4096}).mean(-1);
    return spectrum.flatten().argmax().item<std::int64_t>() * 8000.0 / 4096;
  };
  std::cout << "original   " << note.size(-1) << " samples, " << hertz(note) << " Hz\n";
  std::cout << "speed 1.25 " << faster.size(-1) << " samples, " << hertz(faster) << " Hz\n";
  std::cout << "4 semitones " << higher.size(-1) << " samples, " << hertz(higher) << " Hz\n";
}
