#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& x, std::int64_t window) {
    try {
      sonic::deltas(x, window);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::make_series({1.0f, 2.0f}), 2);
  attempt(pluss::make_series({1, 2}), 5);
}
