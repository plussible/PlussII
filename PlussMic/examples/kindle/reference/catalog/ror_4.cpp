#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ror(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ror: " << e.message() << "\n";
  }
  return 0;
}
