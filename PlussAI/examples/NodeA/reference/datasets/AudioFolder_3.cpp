#include <pluss/ai/sonic.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <numbers>
#include <string>

namespace sonic = pluss::ai::sonic;

// A pure tone at 8000 samples a second.
pluss::Series tone(double hertz, std::int64_t samples) {
  const auto at = pluss::series::arange(0, samples, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  return (at * (2.0 * std::numbers::pi * hertz / 8000.0)).sin() * 0.5;
}

// Two classes of half-second sounds at 8000 samples a second, written as WAV files.
void make_sounds() {
  std::filesystem::create_directories("sounds/high");
  std::filesystem::create_directories("sounds/low");
  sonic::save("sounds/high/1.wav", tone(2000.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/1.wav", tone(200.0, 4000).reshape({1, 4000}), 8000);
  sonic::save("sounds/low/2.wav", tone(300.0, 3000).reshape({1, 3000}), 8000);
}

int main() {
  const auto attempt = [](const std::string& root) {
    try {
      const sonic::AudioFolder folder(root);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("nowhere");
  std::filesystem::create_directories("empty");
  attempt("empty");
  make_sounds();
  sonic::save("sounds/low/3.wav", tone(200.0, 1600).reshape({1, 1600}), 16000);
  attempt("sounds");
}
