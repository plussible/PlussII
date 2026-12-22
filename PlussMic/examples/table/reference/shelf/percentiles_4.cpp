#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  auto out4 = all_missing.percentiles();
  std::cout << out4; std::cout << "\n";
  return 0;
}
