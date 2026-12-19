#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
