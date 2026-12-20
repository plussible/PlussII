#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_parquet("catalog_none.parquet");
  } catch (const pluss::Error& e) {
    std::cout << "save_parquet: " << e.message() << "\n";
  }
  return 0;
}
