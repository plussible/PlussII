#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"group", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"load",  Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings; std::cout << "\n";
  auto groups = readings.features("group");
  auto out = readings.features({"load"}).ts().grouped(groups, 2);
  std::cout << out; std::cout << "\n";
  return 0;
}
