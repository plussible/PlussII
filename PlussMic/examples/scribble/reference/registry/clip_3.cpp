#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 50.0, 9.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.clip(2.0, 8.0) << "\n";
  return 0;
}
