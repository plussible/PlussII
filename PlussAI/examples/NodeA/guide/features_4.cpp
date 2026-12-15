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
  // Measurements of a whole recording: how loud, what pitch, where the sound starts.
  const pluss::Series quiet = pluss::series::randn({8000}, pluss::ScalarType::Float32, 3) * 0.001;
  pluss::Series voice = tone(200.0, 8000, 8000);
  for (int k = 2; k <= 5; ++k) voice = voice + tone(200.0 * k, 8000, 8000) * (1.0 / k);
  const pluss::Series take = quiet.unite({voice * 0.5f}, 0, true);

  const pluss::Series speech = sonic::trim_silence(take, 8000);
  std::cout << "kept " << speech.size(-1) << " of " << take.size(-1) << " samples\n";
  std::cout << "loudness " << sonic::loudness(speech.reshape({1, speech.size(-1)}), 8000).item<float>() << " LKFS\n";
  std::cout << "pitch " << sonic::detect_pitch(voice, 8000, {.low_hz = 120}).mean().item<float>() << " Hz\n";
}
