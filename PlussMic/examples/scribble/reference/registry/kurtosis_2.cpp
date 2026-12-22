#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 10.0}))},
      {"b", Slot(pluss::make_series({2.0, 2.0, 5.0, 1.0}))},
      {"c", Slot(pluss::make_series({9.0, 1.0, 1.0, 4.0}))},
      {"d", Slot(pluss::make_series({3.0, 3.0, 8.0, 2.0}))},
      {"e", Slot(pluss::make_series({1.0, 1.0, 2.0, 9.0}))},
  });
  std::cout << data.kurtosis(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
