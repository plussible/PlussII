#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  const int count = 7;
  std::cout << data.fillnull(count).tabelize().to_string() << "\n";
  std::cout << data.fillnull(pluss::make_series(0.5)).tabelize().to_string() << "\n";
  return 0;
}
