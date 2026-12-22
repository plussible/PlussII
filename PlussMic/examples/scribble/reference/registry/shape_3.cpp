#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  const auto [states, fields] = data.shape();
  std::cout << states << " " << fields << "\n";
  return 0;
}
