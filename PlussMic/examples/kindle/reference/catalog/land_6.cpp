#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.land(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
