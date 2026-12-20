#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_txt("missing.txt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_txt: " << e.message() << "\n";
  }
  return 0;
}
