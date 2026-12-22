#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"all_null", Slot::mix({pluss::series::null, pluss::series::null})}}),
  });
  const auto out = data.fieldaxis().empty();
  std::cout << out.registry(0).nfields() << "\n";
  return 0;
}
