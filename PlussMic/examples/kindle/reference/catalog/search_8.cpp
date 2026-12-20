#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.search().at(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
