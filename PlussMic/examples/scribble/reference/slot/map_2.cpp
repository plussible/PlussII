#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto twice = [](const pluss::scribble::SlotValue& value) { return pluss::scribble::SlotValue(value.as_series() * 2.0); };
  std::cout << data.map(twice) << "\n";
  return 0;
}
