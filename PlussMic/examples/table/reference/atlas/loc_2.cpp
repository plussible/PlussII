#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
  },
      Shelf(pluss::make_series(std::vector<std::int64_t>{2024, 2025})));
  std::cout << data.loc(std::int64_t{2025}) << "\n";
  return 0;
}
