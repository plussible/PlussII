#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.nneginf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nneginf: " << e.message() << "\n";
  }
  return 0;
}
