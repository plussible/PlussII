#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  DataFramePlotOptions options;
  options.default_hue_feature = "cohort";

  auto plot = students.plot(options);
  auto chart1 = plot.scatter("midterm", "final");                 // hue defaults to "cohort"
  auto chart2 = plot.scatter("midterm", "final", std::nullopt);   // std::nullopt explicitly suppresses hue
  std::cout << "panes: " << chart2.panes().size() << "\n";
  return 0;
}
