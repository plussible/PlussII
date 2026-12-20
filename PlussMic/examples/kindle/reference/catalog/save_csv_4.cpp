#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_csv("catalog_none.csv");
  } catch (const pluss::Error& e) {
    std::cout << "save_csv: " << e.message() << "\n";
  }
  return 0;
}
