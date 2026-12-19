#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
