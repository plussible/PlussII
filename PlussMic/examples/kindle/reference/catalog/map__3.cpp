#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  Catalog data;
  try {
    data.map_([](const pluss::kindle::Stream& s) { return s; });
  } catch (const pluss::Error& e) {
    std::cout << "map_: " << e.message() << "\n";
  }
  return 0;
}
