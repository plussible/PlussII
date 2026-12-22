#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Slot(pluss::make_series({2.0, 4.0, 5.0}))},
  });
  std::cout << data.covar() << "\n";
  return 0;
}
