#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.mode() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
