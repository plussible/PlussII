#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.insert(0, "x", Stream(pluss::make_series({0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
