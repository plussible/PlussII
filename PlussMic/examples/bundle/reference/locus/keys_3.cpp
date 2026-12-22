#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  std::cout << data.keys().size() << "\n";
  return 0;
}
