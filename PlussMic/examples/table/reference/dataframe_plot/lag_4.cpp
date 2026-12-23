#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> long_series;
  for (int i = 0; i < 5000; ++i) {
    long_series.push_back(static_cast<double>(i % 50) + 0.01 * i);
  }

  auto big = DataFrame({
      {"trend", Shelf(pluss::make_series(long_series))},
  });

  LagPlotOptions capped;
  capped.max_points = 500;

  auto chart = big.plot().lag("trend", capped);
  chart.save_pdf("trend_lag.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
