#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.minentries() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minentries: " << e.message() << "\n";
  }
  return 0;
}
