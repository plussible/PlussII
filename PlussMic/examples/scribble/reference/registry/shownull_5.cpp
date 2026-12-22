#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({false, false, false}))},
      {"b", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.shownull(pluss::scribble::Axis::Field, true) << "\n";
  return 0;
}
