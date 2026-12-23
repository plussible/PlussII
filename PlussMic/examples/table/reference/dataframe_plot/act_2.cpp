#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = DataFrame({
      {"reading", Shelf(pluss::make_series({4.0, 5.0, 4.5, 6.0, 5.5, 7.0, 6.5}))},
  });

  auto chart = small.plot().act("reading");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
