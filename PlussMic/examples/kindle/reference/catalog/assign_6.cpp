#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.assign("x", Stream(pluss::make_series({1.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "assign: " << e.message() << "\n";
  }
  return 0;
}
