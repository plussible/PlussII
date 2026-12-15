#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

// The values as text, in one line.
std::string values(const pluss::Series& x) {
  return pluss::tils::OutputEngine::join(x.to(pluss::ScalarType::Float32).flatten().items<float>(), " ");
}

int main() {
  // With `each`, every matrix of a batch gets a band of its own.
  const pluss::Series batch = pluss::series::ones({3, 6, 6});
  for (const bool each : {false, true}) {
    const pluss::Series masked = sonic::mask_frequency(batch, {.max_width = 4, .value = -1.0, .each = each, .seed = 9});
    std::cout << "each " << each << "\n";
    for (std::int64_t i = 0; i < 3; ++i) std::cout << "  " << values(masked.select(0, i).mean(-1)) << "\n";
  }
}
