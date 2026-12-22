#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",    Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
  });

  auto three_rows = orders.sample(3);
  std::cout << three_rows; std::cout << "\n";
  return 0;
}
