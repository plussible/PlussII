#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](std::int64_t n_mels, std::int64_t n_freqs) {
    try {
      sonic::inverse_mel(pluss::series::ones({40, 5}), n_freqs, 8000, {.n_mels = n_mels});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(80, 129);
  attempt(40, 1);
}
