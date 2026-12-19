#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.covar() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
