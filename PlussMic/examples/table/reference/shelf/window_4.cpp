#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));

  std::cout << values.window(2, ShelfWindowOp::RollingMin) << "\n";
  std::cout << values.window(2, ShelfWindowOp::RollingMax);
  return 0;
}
