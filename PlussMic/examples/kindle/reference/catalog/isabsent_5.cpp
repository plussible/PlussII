#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isabsent() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
