#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options) << "\n";
  return 0;
}
