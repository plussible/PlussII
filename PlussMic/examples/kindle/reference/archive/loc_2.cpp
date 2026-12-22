#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}}),
  },
      Stream(pluss::make_series(std::vector<std::int64_t>{2024, 2025})));
  std::cout << data.loc(std::int64_t{2025}) << "\n";
  return 0;
}
