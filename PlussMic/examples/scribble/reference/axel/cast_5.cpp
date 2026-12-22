#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_series(std::vector<std::int64_t>{1000000000, 5000000000}))}}),
  });
  std::cout << data.cast().duration().registry(0) << "\n";
  return 0;
}
