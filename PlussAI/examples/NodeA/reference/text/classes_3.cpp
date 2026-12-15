#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The size of a recogniser's output layer is the number of classes.
  const sonic::Alphabet alphabet("abc ");
  const pluss::Series scores = pluss::series::zeros({1, 10, alphabet.classes()});
  std::cout << scores.size(2) << " scores a frame\n";
}
