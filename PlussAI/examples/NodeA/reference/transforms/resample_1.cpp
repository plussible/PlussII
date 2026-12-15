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
  const pluss::Series wave = pluss::make_series({0.0f, 0.5f, 1.0f, 0.5f, 0.0f, -0.5f, -1.0f, -0.5f});

  const pluss::Series up = sonic::resample(wave, 8000, 16000);
  const pluss::Series down = sonic::resample(wave, 8000, 4000);

  std::cout << wave.size(-1) << " samples: " << values(wave) << "\n";
  std::cout << up.size(-1) << " samples: " << values(up) << "\n";
  std::cout << down.size(-1) << " samples: " << values(down) << "\n";
}
