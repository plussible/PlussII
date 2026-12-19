#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << std::boolalpha << (data.identity() == nullptr) << "\n";
  return 0;
}
