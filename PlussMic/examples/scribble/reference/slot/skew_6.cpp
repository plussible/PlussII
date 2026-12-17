#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "skew: " << nothing.skew().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
