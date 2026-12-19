#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.equals(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "equals: " << e.message() << "\n";
  }
  return 0;
}
