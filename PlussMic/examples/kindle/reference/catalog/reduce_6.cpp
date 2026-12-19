#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.reduce({"sum"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce: " << e.message() << "\n";
  }
  return 0;
}
