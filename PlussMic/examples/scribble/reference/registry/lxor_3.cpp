#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto other = Registry({
      {"x", Slot(pluss::make_series({1.0, 1.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.lxor(b) << "\n";
  return 0;
}
