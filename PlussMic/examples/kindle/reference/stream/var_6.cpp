#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "var: " << nothing.var().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
