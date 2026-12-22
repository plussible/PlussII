#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  const auto [depth, states, fields] = data.shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
