#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "corr: " << nothing.corr_with(nothing).to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
