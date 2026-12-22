#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.2345, 2.5555, -3.14159}))},
  });
  std::cout << data.round(2) << "\n";
  return 0;
}
