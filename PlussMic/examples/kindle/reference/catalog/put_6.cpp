#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.put(Stream(pluss::make_series({true})), 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
