#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto rolled_std = load.ts().rolling(2, WindowStatistic::Std);
  std::cout << rolled_std; std::cout << "\n";
  return 0;
}
