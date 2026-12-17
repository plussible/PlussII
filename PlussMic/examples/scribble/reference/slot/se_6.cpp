#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "se: " << nothing.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
