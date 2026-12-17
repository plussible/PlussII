#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.window(3, pluss::table::ShelfWindowOp::RollingSum, 3) << "\n";
  return 0;
}
