#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "sum: " << nothing.sum().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
