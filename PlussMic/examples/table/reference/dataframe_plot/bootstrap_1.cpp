#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"score", Shelf(pluss::make_series({71.0, 85.0, 90.0, 63.0, 78.0, 82.0, 95.0, 68.0}))},
  });

  auto chart = scores.plot().bootstrap("score");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
