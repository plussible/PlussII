#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.cumsum().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
