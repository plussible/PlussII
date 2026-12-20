#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_parquet("missing.parquet") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_parquet: " << e.message() << "\n";
  }
  return 0;
}
