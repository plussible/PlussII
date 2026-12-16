#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.notinf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notinf: " << e.message() << "\n";
  }
  return 0;
}
