#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.reorder({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
