#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  try {
    std::cout << data.sum_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum_depth: " << e.message() << "\n";
  }
  return 0;
}
