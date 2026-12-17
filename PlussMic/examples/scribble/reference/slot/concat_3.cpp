#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto more = Slot(pluss::make_series({9.0, 2.0}));
  std::cout << data.concat(more) << "\n";
  return 0;
}
