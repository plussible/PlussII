#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "prod: " << nothing.prod().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
