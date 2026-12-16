#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.nposinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nposinf: " << e.message() << "\n";
  }
  return 0;
}
