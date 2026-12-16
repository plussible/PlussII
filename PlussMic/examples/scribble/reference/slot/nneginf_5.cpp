#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.nneginf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nneginf: " << e.message() << "\n";
  }
  return 0;
}
