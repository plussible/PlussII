#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
