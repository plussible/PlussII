#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
  },
      Slot(pluss::make_note({"b", "a"})));
  std::cout << data.sort_depth().registry(0) << "\n";
  return 0;
}
