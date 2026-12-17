#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto keep = [](const pluss::scribble::SlotValue& value) { return value.is_null() ? pluss::scribble::SlotValue(pluss::make_series({0.0})) : value; };
  std::cout << data.transform(keep) << "\n";
  return 0;
}
