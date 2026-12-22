#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  const auto [depth, records, keys] = data.shape();
  std::cout << depth << " " << records << " " << keys << "\n";
  return 0;
}
