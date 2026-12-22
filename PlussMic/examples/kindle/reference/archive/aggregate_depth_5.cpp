#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const Archive data;
  try {
    std::cout << data.aggregate_depth([](const std::vector<Catalog>& all) { return all.front(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
