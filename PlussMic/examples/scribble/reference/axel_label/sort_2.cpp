#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}}),
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0}))}}),
  },
      Slot(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.label().sort(false).label().values() << "\n";
  return 0;
}
