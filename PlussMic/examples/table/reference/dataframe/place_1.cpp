#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto profit = Shelf(pluss::make_series({40.0, 35.0, 30.0}));
  auto with_profit = orders.place("profit", profit, "sales", /*after=*/true);
  std::cout << with_profit; std::cout << "\n";
  return 0;
}
