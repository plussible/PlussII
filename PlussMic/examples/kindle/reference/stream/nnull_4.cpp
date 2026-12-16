#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.nnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nnull: " << e.message() << "\n";
  }
  return 0;
}
