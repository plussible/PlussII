#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flowers = DataFrame({
      {"sepal_length", Shelf(pluss::make_series({5.1, 6.7, 5.8, 6.3}))},
      {"petal_length", Shelf(pluss::make_series({1.4, 5.2, 5.1, 6.0}))},
      {"species",      Shelf(pluss::make_note({"setosa", "virginica", "virginica", "virginica"}))},
  });

  auto chart = flowers.plot().auto_plot();
  chart.save_pdf("flowers_auto.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
