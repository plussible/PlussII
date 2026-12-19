#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.notinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notinf: " << e.message() << "\n";
  }
  return 0;
}
