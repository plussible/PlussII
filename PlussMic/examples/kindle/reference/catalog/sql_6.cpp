#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.sql().execute("SELECT 1") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sql: " << e.message() << "\n";
  }
  return 0;
}
