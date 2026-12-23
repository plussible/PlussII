#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide_metrics = DataFrame({
      {"m1", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"m2", Shelf(pluss::make_series({3.0, 2.0, 1.0}))},
      {"m3", Shelf(pluss::make_series({2.0, 3.0, 1.0}))},
      {"m4", Shelf(pluss::make_series({1.0, 1.0, 2.0}))},
      {"m5", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"m6", Shelf(pluss::make_series({0.0, 1.0, 0.0}))},
  });

  auto chart = wide_metrics.plot().auto_plot();
  chart.save_pdf("wide_metrics_auto.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
