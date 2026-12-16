#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.isneginf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isneginf: " << e.message() << "\n";
  }
  return 0;
}
