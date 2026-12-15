#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  const sonic::Alphabet alphabet;

  const auto classes = alphabet.encode("go on");

  std::cout << numbers(classes) << "\n";
  std::cout << alphabet.decode(classes) << "\n";
}
