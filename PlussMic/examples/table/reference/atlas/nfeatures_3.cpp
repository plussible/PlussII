#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << data.nfeatures() << "\n";
  return 0;
}
