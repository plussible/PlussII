#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.pivot_table("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
