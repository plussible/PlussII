#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.percentiles();
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
