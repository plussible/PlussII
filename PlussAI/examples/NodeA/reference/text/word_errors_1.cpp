#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << sonic::word_errors({"turn left now"}, {"turn left now"}) << "\n";
  std::cout << sonic::word_errors({"turn lift now"}, {"turn left now"}) << "\n";
  std::cout << sonic::word_errors({"turn now"}, {"turn left now"}) << "\n";
}
