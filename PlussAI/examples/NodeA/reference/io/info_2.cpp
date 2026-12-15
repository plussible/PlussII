#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <string>
#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

// The samples as text, in one line.
std::string values(const pluss::Series& x) {
  using pluss::tils::OutputEngine;
  return x.is_floating_point()
             ? OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ")
             : OutputEngine::join(x.to(pluss::ScalarType::Int64).flatten().items<std::int64_t>(), " ");
}

int main() {
  // Ten samples, read four at a time: info() says how far to go without loading the file.
  sonic::save("long.wav", pluss::series::arange(0, 10, pluss::Config{}.with_dtype(pluss::ScalarType::Int16)), 8000);

  const std::int64_t samples = sonic::info("long.wav").samples;
  constexpr std::int64_t block = 4;
  for (std::int64_t start = 0; start < samples; start += block) {
    std::cout << values(sonic::load("long.wav", false, start, block).waveform) << "\n";
  }
}
