#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"amount", Shelf(pluss::make_series({5.0, 15.0, 25.0, 35.0}))},
      {"weight", Shelf(pluss::make_series({8.0, 22.0, 12.0, 38.0}))},
      {"region", Shelf(pluss::make_note({"north", "south", "north", "east"}))},
  });

  auto bucketed_pair = orders.features({"amount", "weight"}).bucketize({0.0, 10.0, 20.0, 30.0, 40.0});
  std::cout << bucketed_pair; std::cout << "\n";

  auto bucketed3 = orders.update(bucketed_pair);
  std::cout << bucketed3; std::cout << "\n";
  return 0;
}
