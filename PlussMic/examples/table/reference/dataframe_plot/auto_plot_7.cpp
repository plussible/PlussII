#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> a, b, c;
  for (int i = 0; i < 30; ++i) {
    a.push_back(static_cast<double>(i));
    b.push_back(static_cast<double>(i) * 1.5);
    c.push_back(static_cast<double>(i) * -0.5);
  }

  auto series = DataFrame({
      {"a", Shelf(pluss::make_series(a))},
      {"b", Shelf(pluss::make_series(b))},
      {"c", Shelf(pluss::make_series(c))},
  });

  auto chart = series.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
