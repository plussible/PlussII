#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0, 9.0}), pluss::make_series({true, false, true, true, false}))},
  });
  std::cout << data.mode(false) << "\n";
  return 0;
}
