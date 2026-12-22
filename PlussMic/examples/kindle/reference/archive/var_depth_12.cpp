#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  try {
    std::cout << data.var_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var_depth: " << e.message() << "\n";
  }
  return 0;
}
