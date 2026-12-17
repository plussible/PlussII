#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "csmin: " << nothing.csmin().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
