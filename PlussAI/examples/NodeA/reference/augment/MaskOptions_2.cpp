#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Widths are drawn below max_width.
  const pluss::Series features = pluss::series::ones({1, 100});
  for (std::uint64_t seed = 1; seed <= 4; ++seed) {
    const pluss::Series masked = sonic::mask_time(features, {.max_width = 20, .seed = seed});
    std::cout << "seed " << seed << ": " << (masked == 0.0f).sum().item<std::int64_t>() << " frames blanked\n";
  }
}
