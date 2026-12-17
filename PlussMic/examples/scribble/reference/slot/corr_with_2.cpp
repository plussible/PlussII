#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  const auto enough = x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 5);
  const auto short_of_pairs = x.corr_with(y, pluss::table::ShelfCorrMethod::Pearson, 6);
  std::cout << "5 asked: " << enough.to_dbl() << "\n";
  std::cout << "6 asked: " << (short_of_pairs.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
