#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"x"}))}, {"b", Slot(pluss::make_note({"y"}))}, {"c", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().note().registry(0) << "\n";
  return 0;
}
