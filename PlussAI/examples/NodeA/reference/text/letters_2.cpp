#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet("ACGT");
  std::cout << alphabet.letters() << "\n";
}
