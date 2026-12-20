#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto left = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto right = Catalog({{"v", Stream(pluss::make_series({3.0, 4.0})).with_label(pluss::table::Shelf(pluss::make_note({"b", "c"})))}});
  std::cout << left.extend(right) << "\n";
  return 0;
}
