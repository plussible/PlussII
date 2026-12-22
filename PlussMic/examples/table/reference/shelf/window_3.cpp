#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));

  auto out = values.window(3, ShelfWindowOp::RollingMean, 3);
  std::cout << out; std::cout << "\n";
  return 0;
}
