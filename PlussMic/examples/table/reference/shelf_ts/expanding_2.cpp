#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = values.ts().expanding(WindowStatistic::Var);
  std::cout << out2; std::cout << "\n";
  return 0;
}
