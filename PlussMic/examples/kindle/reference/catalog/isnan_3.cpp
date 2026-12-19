#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnan: " << e.message() << "\n";
  }
  return 0;
}
