#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({9.0, 2.0, 9.0, 4.0, 9.0}), pluss::make_series({false, true, false, true, false}))},
  });
  std::cout << data.interp() << "\n";
  return 0;
}
