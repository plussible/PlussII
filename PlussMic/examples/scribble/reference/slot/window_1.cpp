#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "RollingSum\n" << data.window(2, pluss::table::ShelfWindowOp::RollingSum) << "\n";
  std::cout << "RollingMean\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMean) << "\n";
  std::cout << "RollingMin\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMin) << "\n";
  std::cout << "RollingMax\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMax) << "\n";
  return 0;
}
