#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({3.0}))}}),
  },
      Slot(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth(false).labels().value() << "\n";
  return 0;
}
