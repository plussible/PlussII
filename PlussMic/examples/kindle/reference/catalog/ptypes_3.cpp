#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ptypes() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptypes: " << e.message() << "\n";
  }
  return 0;
}
