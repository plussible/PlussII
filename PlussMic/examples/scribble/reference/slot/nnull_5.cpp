#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.nnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nnull: " << e.message() << "\n";
  }
  return 0;
}
