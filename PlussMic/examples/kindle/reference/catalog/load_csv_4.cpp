#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_csv("missing.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_csv: " << e.message() << "\n";
  }
  return 0;
}
