#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fillnan(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
