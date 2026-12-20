#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto left = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto right = Catalog({{"v", Stream(pluss::make_series({3.0, 4.0})).with_label(pluss::table::Shelf(pluss::make_note({"b", "c"})))}});
  try {
    std::cout << left.extend(right, pluss::table::FrameMatchRule::Unite, false, true) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
