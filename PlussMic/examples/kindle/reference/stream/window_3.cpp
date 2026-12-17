#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.window(2, pluss::table::ShelfWindowOp::RollingSum).to_string() << "\n";
  std::cout << data.window(2, pluss::table::ShelfWindowOp::RollingSum, 2).to_string() << "\n";
  return 0;
}
