#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated_amount = Shelf(pluss::make_series({300.0, 320.0, 340.0, 175.0, 185.0}));
  repeated_amount = repeated_amount.name("amount");

  auto repeated_city = Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}));
  repeated_city = repeated_city.name("city");

  BarPlotOptions options;
  options.ci_enabled = true;
  options.ci_level = 0.90;

  auto chart = repeated_amount.plot().bar(repeated_city, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
