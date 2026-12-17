#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "se: " << nothing.se().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
