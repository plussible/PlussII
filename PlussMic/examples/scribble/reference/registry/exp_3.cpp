#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({0.0, 1.0, 2.0, -1.0}))},
      {"b", Slot(pluss::make_series({-1.0, 2.0, 1.0, 0.0}))},
  });
  std::cout << data.exp() << "\n";
  return 0;
}
