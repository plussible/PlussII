#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto parts_df = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Tema"}))},
      {"product", Shelf(pluss::make_series({200.0, 120.0}))},
      {"support", Shelf(pluss::make_series({80.0, 40.0}))},
      {"other",   Shelf(pluss::make_series({15.0, 10.0}))},
  });

  std::vector<std::string_view> parts{"product", "support", "other"};
  auto chart = parts_df.plot().bar_stacked("city", parts);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
