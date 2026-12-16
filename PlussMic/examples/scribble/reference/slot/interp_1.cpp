#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({false, true, false, false, true, false}));
  std::cout << data.interp().tabelize().to_string() << "\n";
  return 0;
}
