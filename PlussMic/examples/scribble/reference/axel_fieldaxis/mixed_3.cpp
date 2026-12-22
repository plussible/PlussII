#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false}))}}),
  });
  const auto out = data.fieldaxis().mixed();
  std::cout << out.registry(0).nfields() << "\n";
  return 0;
}
