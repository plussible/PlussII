#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto is_middle = orders.features("id") == 2.0;
  auto out = orders.features({"sales"}).put(is_middle, pluss::series::null);
  std::cout << orders.update(out);
  return 0;
}
