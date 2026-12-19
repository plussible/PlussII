#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fillabsent(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
