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

  auto signal = Shelf(pluss::make_series(wave));
  signal = signal.name("signal");
  ActPlotOptions options;
  options.max_lag = 12;
  options.confidence_level = 0.99;

  auto chart = signal.plot().act(options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
