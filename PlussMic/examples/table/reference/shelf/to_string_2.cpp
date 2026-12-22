#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  display::DisplayOptions options;
  options.terminal_height = 12;

  std::vector<double> values;
  for (int i = 0; i < 30; ++i) {
    values.push_back(static_cast<double>(i));
  }
  auto series = Shelf(pluss::make_series(values));

  auto out = series.to_string(options);
  std::cout << out; std::cout << "\n";
  return 0;
}
