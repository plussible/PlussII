#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0}))},
  });

  auto chart = scores.plot().violin();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
