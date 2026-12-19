#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.truediv(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "truediv: " << e.message() << "\n";
  }
  return 0;
}
