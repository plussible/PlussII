#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      Registry({{"price", Slot(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.mean_depth() << "\n";
  pluss::scribble::AxelDepthReduceOptions options;
  options.states.skipnull = false;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
