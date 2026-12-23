#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numeric_class = DataFrame({
      {"x1",   Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"x2",   Shelf(pluss::make_series({4.0, 3.0, 2.0, 1.0}))},
      {"x3",   Shelf(pluss::make_series({2.0, 2.0, 3.0, 3.0}))},
      {"code", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))},
  });

  auto chart = numeric_class.plot().radviz({"x1", "x2", "x3"}, "code");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
