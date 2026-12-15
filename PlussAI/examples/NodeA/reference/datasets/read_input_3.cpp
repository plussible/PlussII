#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  try {
    sonic::read_input("missing.wav");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
