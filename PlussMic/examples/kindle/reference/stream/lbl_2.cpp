#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.lbl().set(pluss::table::Shelf(pluss::make_note({"x", "y", "z"}))).to_string() << "\n";
  return 0;
}
