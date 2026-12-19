#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.cumsum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumsum: " << e.message() << "\n";
  }
  return 0;
}
