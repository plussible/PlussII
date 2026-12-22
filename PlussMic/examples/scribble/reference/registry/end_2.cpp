#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry(std::vector<std::pair<std::string, Slot>>{});
  std::cout << std::boolalpha << (data.begin() == data.end()) << "\n";
  return 0;
}
