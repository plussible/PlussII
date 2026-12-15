#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet;
  try {
    alphabet.encode("route 66");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
