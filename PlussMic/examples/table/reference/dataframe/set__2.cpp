#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::vector<std::string_view> names{"profit"};
  std::vector<Shelf> values{Shelf(pluss::make_series({40.0, 35.0, 30.0}))};
  orders.set_(names, values);
  std::cout << orders; std::cout << "\n";
  return 0;
}
