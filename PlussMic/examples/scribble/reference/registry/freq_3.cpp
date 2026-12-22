#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_series({1.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << sales.freq() << "\n";
  return 0;
}
