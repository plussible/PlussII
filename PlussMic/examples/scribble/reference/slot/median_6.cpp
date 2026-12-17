#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "median: " << nothing.median().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  return 0;
}
