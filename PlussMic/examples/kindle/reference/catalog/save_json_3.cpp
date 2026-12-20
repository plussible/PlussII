#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_json("catalog_none.json");
  } catch (const pluss::Error& e) {
    std::cout << "save_json: " << e.message() << "\n";
  }
  return 0;
}
