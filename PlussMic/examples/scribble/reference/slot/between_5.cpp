#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({4.0, 4.0, 4.0}));
  const auto low = Slot(pluss::make_series({1.0, 4.0, 5.0}));
  const auto high = Slot(pluss::make_series({4.0, 6.0, 9.0}));
  std::cout << data.between(low, high).tabelize().to_string() << "\n";
  return 0;
}
