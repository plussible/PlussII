#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({-3.0, 1.5, -0.0, 4.0}))},
      {"b", Slot(pluss::make_series({4.0, -0.0, 1.5, -3.0}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
