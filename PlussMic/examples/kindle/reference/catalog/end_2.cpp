#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog(std::vector<std::pair<std::string, Stream>>{});
  std::cout << std::boolalpha << (data.begin() == data.end()) << "\n";
  return 0;
}
