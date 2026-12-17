#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto named = data.with_label(pluss::table::Shelf(pluss::make_note({"a", "b", "c", "d", "e"})));
  std::cout << std::boolalpha << data.has_label() << " " << named.has_label() << "\n";
  return 0;
}
