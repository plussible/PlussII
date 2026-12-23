#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto coded = DataFrame({
      {"tier_code", Shelf(pluss::make_series({1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"score",     Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0, 60.0, 82.0}))},
  });

  auto chart = coded.plot().violin("score", "tier_code");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
