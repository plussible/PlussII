#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flowers = DataFrame({
      {"sepal_length", Shelf(pluss::make_series({5.1, 6.7, 5.8, 6.3}))},
      {"sepal_width",  Shelf(pluss::make_series({3.5, 3.0, 2.7, 3.3}))},
      {"petal_length", Shelf(pluss::make_series({1.4, 5.2, 5.1, 6.0}))},
      {"species",      Shelf(pluss::make_note({"setosa", "virginica", "virginica", "virginica"}))},
  });
  ParallelPlotOptions options;
  options.labels = {"Sepal L.", "Sepal W.", "Petal L."};
  options.alpha = 0.7;
  options.normalize = false;

  auto chart = flowers.plot().parallel({"sepal_length", "sepal_width", "petal_length"}, "species", options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
