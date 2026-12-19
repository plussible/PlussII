#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.lxor(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
