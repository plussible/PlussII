#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry::clear_cache();
  const auto [hits, misses] = Registry::cache_stats();
  std::cout << hits << " " << misses << "\n";
  return 0;
}
