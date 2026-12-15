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

// The shape as text, e.g. [2, 40, 51].
std::string shape(const pluss::Series& x) {
  return "[" + pluss::tils::OutputEngine::join(x.sizes(), ", ") + "]";
}

int main() {
  // Two channels kept, or averaged into one.
  const pluss::Series stereo = tone(440.0, 800).reshape({1, 800}).expand({2, 800});
  sonic::save("stereo.wav", stereo, 8000);
  std::cout << shape(sonic::read_input("stereo.wav")) << "\n";
  std::cout << shape(sonic::read_input("stereo.wav", {.mono = false})) << "\n";
}
