#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.sub(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sub: " << e.message() << "\n";
  }
  return 0;
}
