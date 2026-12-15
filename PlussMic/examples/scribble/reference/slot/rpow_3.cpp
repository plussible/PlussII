#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}), pluss::make_series({true, false, true}));
  const auto other = Slot(pluss::make_series({2.0, 1.0, 0.5}));
  std::cout << data.rpow(other).tabelize().to_string() << "\n";
  return 0;
}
