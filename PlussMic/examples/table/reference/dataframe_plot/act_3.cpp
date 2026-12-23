#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto series = DataFrame({
      {"signal", Shelf(pluss::make_series(wave))},
  });
  ActPlotOptions options;
  options.max_lag = 12;
  options.confidence_level = 0.99;
  options.trace_width = 2.0F;

  auto chart = series.plot().act("signal", options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
