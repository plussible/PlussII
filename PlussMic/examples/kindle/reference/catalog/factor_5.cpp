#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.factor("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
