#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.eq(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "eq: " << e.message() << "\n";
  }
  return 0;
}
