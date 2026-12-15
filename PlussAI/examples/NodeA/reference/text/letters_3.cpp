#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Class i is letters()[i - 1]; class 0 is the blank and has no letter.
  const sonic::Alphabet alphabet("xyz");
  for (std::int64_t i = 1; i < alphabet.classes(); ++i) std::cout << i << " = " << alphabet.letters()[i - 1] << "\n";
}
