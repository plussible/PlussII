#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  std::vector<std::int64_t> picks2{-1, -2};
  auto out2 = scores.take(picks2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
