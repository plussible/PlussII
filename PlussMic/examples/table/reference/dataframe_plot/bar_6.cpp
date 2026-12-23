#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({300.0, 320.0, 340.0, 175.0, 185.0}))},
  });

  BarPlotOptions ci_options;
  ci_options.ci_enabled = true;
  ci_options.ci_level = 0.90;

  auto chart = repeated.plot().bar("city", "amount", ci_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
