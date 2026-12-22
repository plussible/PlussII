#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.all(pluss::scribble::Axis::Field, false) << "\n";
  return 0;
}
