#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.234, 2.5, 3.5, -1.5}))},
  });
  std::cout << data.round() << "\n";
  return 0;
}
