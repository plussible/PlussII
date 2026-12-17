#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "skew: " << nothing.skew().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
