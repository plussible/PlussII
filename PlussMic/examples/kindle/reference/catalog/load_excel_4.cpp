#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_excel("missing.xlsx") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_excel: " << e.message() << "\n";
  }
  return 0;
}
