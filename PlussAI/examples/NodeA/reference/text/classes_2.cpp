#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << sonic::Alphabet("yn").classes() << "\n";
  std::cout << sonic::Alphabet("abcdefghijklmnopqrstuvwxyz '.,?").classes() << "\n";
}
