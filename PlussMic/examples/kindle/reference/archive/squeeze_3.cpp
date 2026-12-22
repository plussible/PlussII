#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().keys() == data.catalog(0).keys()) << "\n";
  return 0;
}
