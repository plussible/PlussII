#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.fields = pluss::scribble::AxelFieldDomain::Left;
  std::cout << data.mean_depth(options) << "\n";
  options.fields = pluss::scribble::AxelFieldDomain::Right;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
