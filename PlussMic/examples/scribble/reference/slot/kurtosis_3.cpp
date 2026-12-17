#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto two = Slot(pluss::make_series({2.0, 3.0}));
  const auto flat = Slot(pluss::make_series({2.0, 2.0, 2.0, 2.0}));
  const auto result = two.kurtosis();
  std::cout << "two values: " << (result.is_null() ? "NULL" : "a value") << "\n";
  std::cout << "equal values: " << flat.kurtosis().to_dbl() << "\n";
  return 0;
}
