#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog::clear_cache();
  const auto [hits, misses] = Catalog::cache_stats();
  std::cout << hits << " " << misses << "\n";
  return 0;
}
