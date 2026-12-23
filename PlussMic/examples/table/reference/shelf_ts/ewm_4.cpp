#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out3 = values.ts().ewm(0.5, WindowStatistic::Var);
  std::cout << out3; std::cout << "\n";
  return 0;
}
