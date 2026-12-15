#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // A pitch that changes: 320 Hz, then 500 Hz. `low_hz` is set close below them.
  const pluss::Series wave = tone(320.0, 4000).unite({tone(500.0, 4000)}, 0, true);

  const pluss::Series pitch = sonic::detect_pitch(wave, 8000, {.frame_seconds = 0.02, .smoothing = 5, .low_hz = 280});

  std::cout << shape(pitch) << "\n";
  std::cout << values(pitch) << "\n";
}
