#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.matching = pluss::scribble::AxelDepthMatching::Label;
  try {
    std::cout << data.mean_depth(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mean_depth: " << e.message() << "\n";
  }
  return 0;
}
