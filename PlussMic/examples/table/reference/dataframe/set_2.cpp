#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  orders.set({"cost", "region"}) = {
      Shelf(pluss::make_series({60.0, 85.0, 60.0})),
      Shelf(pluss::make_note({"South", "North", "South"})),
  };
  std::cout << orders; std::cout << "\n";
  return 0;
}
