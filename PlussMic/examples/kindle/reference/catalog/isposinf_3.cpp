#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.isposinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isposinf: " << e.message() << "\n";
  }
  return 0;
}
