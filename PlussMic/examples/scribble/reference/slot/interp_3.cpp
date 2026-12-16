#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({10.0, 0.0, 0.0, 40.0}), pluss::make_series({true, false, false, true}));
  std::cout << data.interp().tabelize().to_string() << "\n";
  return 0;
}
