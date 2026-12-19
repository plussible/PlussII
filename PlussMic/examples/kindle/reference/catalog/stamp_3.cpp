#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.stamp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stamp: " << e.message() << "\n";
  }
  return 0;
}
