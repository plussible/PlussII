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
  // Fewer levels, coarser codes.
  const pluss::Series wave = pluss::make_series({-1.0f, -0.1f, 0.0f, 0.1f, 1.0f});
  for (const std::int64_t levels : {2, 16, 256, 1024}) {
    std::cout << levels << " levels: " << values(sonic::mulaw_encode(wave, levels)) << "\n";
  }
}
