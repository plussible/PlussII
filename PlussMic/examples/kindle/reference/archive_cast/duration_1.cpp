#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_series(std::vector<std::int64_t>{1000000000, 5}))}}),
  });
  std::cout << data.cast().duration() << "\n";
  return 0;
}
