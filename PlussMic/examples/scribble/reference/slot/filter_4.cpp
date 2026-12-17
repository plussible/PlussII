#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto big = data.filter([](const pluss::scribble::SlotValue& value) { return value.to_dbl() > 2.0; });
  std::cout << big << "\n";
  return 0;
}
