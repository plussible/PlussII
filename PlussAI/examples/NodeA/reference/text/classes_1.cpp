#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet;
  std::cout << alphabet.letters().size() << " letters, " << alphabet.classes() << " classes\n";
}
