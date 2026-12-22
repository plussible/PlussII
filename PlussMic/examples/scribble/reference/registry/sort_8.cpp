#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"y", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.sort(true, false).by("x").yield() << "\n";
  return 0;
}
