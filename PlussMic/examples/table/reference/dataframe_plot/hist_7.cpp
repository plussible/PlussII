#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  DataFramePlotOptions plot_options;
  plot_options.default_bins = 8;

  auto plot = exams.plot(plot_options);
  auto explicit_20 = plot.hist("midterm", 20);  // requests 20 explicitly...
  auto implicit_20 = plot.hist("midterm");      // ...same as leaving it at the default
  std::cout << "panes: " << implicit_20.panes().size() << "\n";
  return 0;
}
