#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-2.0, -7.0, 5.0}), pluss::make_series({true, false, true}));
  std::cout << data.abs().tabelize().to_string() << "\n";
  return 0;
}
