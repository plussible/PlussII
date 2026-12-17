#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto flat = Slot(pluss::make_series({3.0, 3.0, 3.0, 3.0, 3.0}));
  const auto result = x.corr_with(flat);
  std::cout << "value: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
