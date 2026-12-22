#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  std::cout << std::boolalpha << data.empty() << "\n";
  return 0;
}
