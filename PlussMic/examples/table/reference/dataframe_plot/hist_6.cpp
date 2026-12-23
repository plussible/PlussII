#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  HistPlotOptions hist_options;
  hist_options.bins = 10;
  hist_options.alpha = 0.8;
  hist_options.line_width = 1.4;

  auto chart = exams.plot().hist("midterm", hist_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
