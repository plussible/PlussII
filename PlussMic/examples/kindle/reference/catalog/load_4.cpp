#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load("xyz", "catalog_demo.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
