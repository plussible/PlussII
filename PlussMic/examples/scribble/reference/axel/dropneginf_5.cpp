#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, -std::numeric_limits<double>::infinity(), 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, -std::numeric_limits<double>::infinity()}))}}),
  });
  std::cout << data.dropneginf({"score"}).registry(0) << "\n";
  return 0;
}
