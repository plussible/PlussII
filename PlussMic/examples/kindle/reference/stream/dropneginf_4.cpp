#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.dropneginf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropneginf: " << e.message() << "\n";
  }
  return 0;
}
