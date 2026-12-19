#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.rmod(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rmod: " << e.message() << "\n";
  }
  return 0;
}
