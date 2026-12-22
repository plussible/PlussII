#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  const std::unordered_map<std::string, pluss::mic::FillValue> fills = {{"visits", pluss::mic::FillValue(-1.0)}};
  std::cout << data.tabelize(fills) << "\n";
  return 0;
}
