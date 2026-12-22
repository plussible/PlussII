#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const Atlas data;
  try {
    std::cout << data.aggregate_depth([](const std::vector<DataFrame>& all) { return all.front(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
