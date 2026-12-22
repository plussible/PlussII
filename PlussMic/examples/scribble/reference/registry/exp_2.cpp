#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({0.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.exp() << "\n";
  return 0;
}
