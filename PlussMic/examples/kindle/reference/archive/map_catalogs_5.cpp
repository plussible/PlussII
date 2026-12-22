#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const Archive data;
  try {
    std::cout << data.map_catalogs([](const Catalog& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_catalogs: " << e.message() << "\n";
  }
  return 0;
}
