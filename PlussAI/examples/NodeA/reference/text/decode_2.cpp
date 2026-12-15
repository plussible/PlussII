#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Blanks, class 0, are left out.
  const sonic::Alphabet alphabet;
  std::cout << alphabet.decode({0, 3, 0, 0, 1, 20, 0}) << "\n";
}
