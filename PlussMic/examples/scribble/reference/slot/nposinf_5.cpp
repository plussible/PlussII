#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.nposinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nposinf: " << e.message() << "\n";
  }
  return 0;
}
