#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
      {"y", Slot(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.ffill() << "\n";
  return 0;
}
