#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  std::vector<std::int64_t> picks{2, 0, 0};
  auto out = scores.take(picks);
  std::cout << out; std::cout << "\n";
  return 0;
}
