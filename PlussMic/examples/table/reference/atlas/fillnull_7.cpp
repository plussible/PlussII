#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"took", Shelf(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).frame(0) << "\n";
  return 0;
}
