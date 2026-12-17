#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << std::boolalpha << named.lbl().has() << "\n";
  std::cout << named.lbl().values().to_string() << "\n";
  return 0;
}
