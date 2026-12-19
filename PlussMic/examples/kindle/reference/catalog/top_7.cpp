#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.top("score", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
