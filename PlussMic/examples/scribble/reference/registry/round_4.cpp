#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.26, 2.0, 3.14}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.round(1) << "\n";
  return 0;
}
