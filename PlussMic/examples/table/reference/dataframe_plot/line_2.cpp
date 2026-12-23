#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  DataFramePlotOptions options;
  options.default_x_feature = "month";

  auto plot = sales.plot(options);
  auto chart1 = plot.line("amount");         // x defaults to "month"
  auto chart2 = plot.line("cost");           // also defaults to "month"
  auto chart3 = plot.line("cost", "amount"); // explicit x_feature="cost" overrides the default
  std::cout << "panes: " << chart3.panes().size() << "\n";
  return 0;
}
