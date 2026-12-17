#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "var: " << nothing.var().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
