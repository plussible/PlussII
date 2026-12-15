#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](std::int64_t n_freqs, const sonic::MelOptions& o) {
    try {
      sonic::mel_filters(n_freqs, 8000, o);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(1, {});
  attempt(201, {.n_mels = 0});
  attempt(201, {.f_min = 500.0, .f_max = 400.0});
}
