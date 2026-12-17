#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "with gaps: " << gaps.se().to_dbl() << "\n";
  const auto result = one.se();
  std::cout << "one value: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
