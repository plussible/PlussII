#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}, {"score", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().duration().registry(0).nfields() << "\n";
  return 0;
}
