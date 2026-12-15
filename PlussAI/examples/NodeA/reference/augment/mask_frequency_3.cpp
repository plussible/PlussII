#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Without a seed of its own, a call follows pluss's seed: seeding it repeats the run.
  const pluss::Series features = pluss::series::ones({8, 8});
  pluss::rng_seed(5);
  const pluss::Series a = sonic::mask_frequency(features, {.max_width = 6});
  const pluss::Series b = sonic::mask_frequency(features, {.max_width = 6});
  pluss::rng_seed(5);
  const pluss::Series c = sonic::mask_frequency(features, {.max_width = 6});

  std::cout << "blanked " << (a == 0.0f).sum().item<std::int64_t>() << ", " << (b == 0.0f).sum().item<std::int64_t>() << ", "
            << (c == 0.0f).sum().item<std::int64_t>() << "\n";
  std::cout << "first and third alike: " << ((a - c).abs().max().item<float>() == 0.0f) << "\n";
}
