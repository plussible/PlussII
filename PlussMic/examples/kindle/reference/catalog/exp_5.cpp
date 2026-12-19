#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.exp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
