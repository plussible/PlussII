#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  const auto last = named.tail(1);
  if (const auto& labels = last.label()) std::cout << labels->to_string() << "\n";
  return 0;
}
