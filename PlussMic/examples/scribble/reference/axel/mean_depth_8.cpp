#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}).labels().set(pluss::make_note({"x", "y"})),
      Registry({{"price", Slot(pluss::make_series({20.0, 10.0}))}}).labels().set(pluss::make_note({"y", "x"})),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.matching = pluss::scribble::AxelDepthMatching::Label;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
