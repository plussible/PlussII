#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  try {
    sonic::gain(pluss::make_series({1, 2}), 6.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
