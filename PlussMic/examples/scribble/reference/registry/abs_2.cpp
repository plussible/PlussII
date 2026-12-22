#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-3.0, 1.5, -0.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
