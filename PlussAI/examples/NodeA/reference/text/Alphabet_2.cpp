#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  // Your own letters: digits for reading numbers aloud.
  const sonic::Alphabet digits("0123456789");
  std::cout << digits.classes() << " classes: " << numbers(digits.encode("2026")) << "\n";
}
