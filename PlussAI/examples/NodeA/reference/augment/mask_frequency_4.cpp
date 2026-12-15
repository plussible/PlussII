#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, std::int64_t width) {
    try {
      sonic::mask_frequency(x, {.max_width = width});
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::series::ones({4, 8}), 100);
  attempt(pluss::series::ones({4, 8}), -1);
  attempt(pluss::series::ones({8}), 2);
}
