#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, -0.5f, 0.25f});
  std::cout << "same rate " << values(sonic::resample(wave, 8000, 8000)) << "\n";

  const auto attempt = [](const pluss::Series& x, std::int64_t from, sonic::ResampleOptions options) {
    try {
      sonic::resample(x, from, 4000, options);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(wave, 0, {});
  attempt(wave, 8000, {.rolloff = 1.5});
  attempt(wave.to(pluss::ScalarType::Int16), 8000, {});
}
