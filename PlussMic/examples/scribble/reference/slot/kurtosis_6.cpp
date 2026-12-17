#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "kurtosis: " << nothing.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
