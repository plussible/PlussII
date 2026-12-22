#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({1.0, 2.0, 3.0, 10.0, 2.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
  });
  std::cout << data.kurtosis() << "\n";
  return 0;
}
