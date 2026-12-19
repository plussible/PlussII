#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.cumprod() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cumprod: " << e.message() << "\n";
  }
  return 0;
}
