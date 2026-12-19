#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dropnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnan: " << e.message() << "\n";
  }
  return 0;
}
