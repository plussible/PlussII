#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> wave;
  for (int i = 0; i < 60; ++i) {
    wave.push_back(std::sin(static_cast<double>(i) * 0.5) + 0.1 * (i % 3));
  }

  auto series = DataFrame({
      {"signal", Shelf(pluss::make_series(wave))},
  });

  auto chart = series.plot().act("signal");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
