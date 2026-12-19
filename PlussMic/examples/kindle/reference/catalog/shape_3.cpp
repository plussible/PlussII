#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog(std::vector<std::pair<std::string, Stream>>{});
  const auto [entries, keys] = data.shape();
  std::cout << entries << " " << keys << "\n";
  return 0;
}
