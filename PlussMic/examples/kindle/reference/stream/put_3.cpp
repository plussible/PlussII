#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, "lime").to_string() << "\n";
  return 0;
}
