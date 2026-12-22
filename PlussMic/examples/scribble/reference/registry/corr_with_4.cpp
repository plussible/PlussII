#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  const auto other = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({5.0, 3.0, 4.0, 1.0, 2.0}))},
  });
  const std::vector<Registry> others = {other, other};
  std::cout << data.corr_with(others) << "\n";
  return 0;
}
