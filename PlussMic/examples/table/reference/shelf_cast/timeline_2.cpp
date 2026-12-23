#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto dates = Shelf(pluss::make_series(std::vector<std::int64_t>{20240101, 20240229}, {2}));
  auto epoch = Shelf(pluss::make_series(std::vector<std::int64_t>{1704067200000000000LL}, {1}));

  std::cout << dates.cast().timeline();
  std::cout << epoch.cast().timeline();
  return 0;
}
