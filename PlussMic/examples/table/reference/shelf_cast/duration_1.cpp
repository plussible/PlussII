#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto ticks = Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}));

  std::cout << ticks.cast().duration();
  return 0;
}
