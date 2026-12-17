#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "RollingSum\n" << data.window(2, pluss::table::ShelfWindowOp::RollingSum).to_string() << "\n";
  std::cout << "RollingMean\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMean).to_string() << "\n";
  std::cout << "RollingMin\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMin).to_string() << "\n";
  std::cout << "RollingMax\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMax).to_string() << "\n";
  return 0;
}
