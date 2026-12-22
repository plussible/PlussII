#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  using namespace pluss::table;

  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  });

  auto chart = sales.plot().line("month", "amount");
  chart.save_png("monthly_sales.png");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
