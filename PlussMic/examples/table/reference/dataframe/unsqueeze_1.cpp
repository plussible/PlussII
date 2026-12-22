#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });

  auto atlas = orders.unsqueeze();
  std::cout << atlas.depth() << "\n";
  std::cout << atlas.frame(0).equals(orders) << "\n";
  std::cout << atlas.axis0_labels().has_value() << "\n";
  return 0;
}
