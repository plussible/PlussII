#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.ffill(1).tabelize().to_string() << "\n";
  return 0;
}
