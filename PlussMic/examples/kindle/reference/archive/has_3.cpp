#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}, {"b", Stream(pluss::make_series({3.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("b")) << "\n";
  return 0;
}
