#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.csmax() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmax: " << e.message() << "\n";
  }
  return 0;
}
