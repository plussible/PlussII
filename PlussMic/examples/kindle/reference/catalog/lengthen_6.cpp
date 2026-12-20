#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.lengthen() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
