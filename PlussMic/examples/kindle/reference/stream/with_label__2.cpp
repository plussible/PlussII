#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  named.with_label_(pluss::table::Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << named.to_string() << "\n";
  return 0;
}
