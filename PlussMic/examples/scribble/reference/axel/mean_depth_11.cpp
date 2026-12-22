#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  try {
    std::cout << data.mean_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mean_depth: " << e.message() << "\n";
  }
  return 0;
}
