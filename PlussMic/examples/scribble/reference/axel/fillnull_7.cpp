#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"took", Slot(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).registry(0) << "\n";
  return 0;
}
