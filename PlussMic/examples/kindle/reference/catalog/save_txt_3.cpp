#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_txt("catalog_none.txt");
  } catch (const pluss::Error& e) {
    std::cout << "save_txt: " << e.message() << "\n";
  }
  return 0;
}
