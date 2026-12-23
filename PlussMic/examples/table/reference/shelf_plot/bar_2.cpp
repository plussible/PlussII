#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  auto city = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  city = city.name("city");

  auto chart = amount.plot().bar(city);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
