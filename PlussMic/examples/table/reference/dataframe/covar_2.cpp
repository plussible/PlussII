#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });
  StatisticOptions population_options;
  population_options.ddof = 0;

  auto out = sample.covar(population_options);
  std::cout << out; std::cout << "\n";
  return 0;
}
