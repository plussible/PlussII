#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"took", Slot(pluss::duration::seconds(std::vector<std::int64_t>{30}))}, {"score", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().timeline().registry(0).nfields() << "\n";
  return 0;
}
