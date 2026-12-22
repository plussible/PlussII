#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  auto titled = orders.title("sales_report");
  std::cout << titled; std::cout << "\n";
  std::cout << orders.title() << "\n";
  return 0;
}
