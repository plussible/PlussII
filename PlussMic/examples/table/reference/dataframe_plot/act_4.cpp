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
  ActPlotOptions bare_options;
  bare_options.show_confidence_band = false;

  auto chart = series.plot().act("signal", bare_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
