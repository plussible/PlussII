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

int main() {
  const pluss::Series wave = tone(440.0, 8000);
  const auto first = [&](const sonic::LfccOptions& o) {
    return values(sonic::lfcc(wave, 8000, o, {.n_fft = 256}).select(-1, 10));
  };
  std::cout << "decibels, orthonormal " << first({.n_lfcc = 3, .n_filters = 40}) << "\n";
  std::cout << "natural logarithm     " << first({.n_lfcc = 3, .n_filters = 40, .log_linear = true}) << "\n";
  std::cout << "not orthonormal       " << first({.n_lfcc = 3, .n_filters = 40, .ortho = false}) << "\n";
}
