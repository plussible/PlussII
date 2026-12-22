#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  const auto shape = data.shape();
  std::cout << shape.first << "\n";
  std::cout << shape.second << "\n";
  return 0;
}
