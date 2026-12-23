#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric_groups = DataFrame({
      {"group_id", Shelf(pluss::make_series({1, 1, 2, 2}))},
      {"load",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });

  auto out2 = numeric_groups.ts().grouped("group_id", 2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
