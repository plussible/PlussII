#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });
  DataFramePlotOptions options;
  options.default_x_feature = "month";

  auto accessor = sales.plot(options);
  auto chart = accessor.line("amount");  // uses "month" as x automatically
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
