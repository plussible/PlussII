#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.nentries() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nentries: " << e.message() << "\n";
  }
  return 0;
}
