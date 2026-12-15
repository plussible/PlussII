#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  // Upper case is read as lower case when only lower case is in the letters.
  const sonic::Alphabet alphabet;
  std::cout << numbers(alphabet.encode("Don't")) << "\n";
  std::cout << numbers(sonic::Alphabet("aA").encode("aA")) << "\n";
}
