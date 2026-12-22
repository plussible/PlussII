#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1234.0, 1250.0, 99.0}))},
  });
  std::cout << data.round(-2) << "\n";
  return 0;
}
