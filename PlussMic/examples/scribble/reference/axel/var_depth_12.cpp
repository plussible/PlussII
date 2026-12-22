#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  try {
    std::cout << data.var_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var_depth: " << e.message() << "\n";
  }
  return 0;
}
