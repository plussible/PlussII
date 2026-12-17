#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "max: " << nothing.max().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "max: " << e.message() << "\n";
  }
  return 0;
}
