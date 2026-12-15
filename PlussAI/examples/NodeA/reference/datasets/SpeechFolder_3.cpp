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
  const auto attempt = [] {
    try {
      const sonic::SpeechFolder folder("speech", {.sample_rate = 8000});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt();
  std::filesystem::create_directories("speech");
  attempt();
  sonic::save("speech/1.wav", tone(300.0, 800).reshape({1, 800}), 8000);
  attempt();
}
