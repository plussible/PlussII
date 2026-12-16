#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.nnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nnan: " << e.message() << "\n";
  }
  return 0;
}
