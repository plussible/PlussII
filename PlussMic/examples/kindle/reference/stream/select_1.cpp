#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Stream(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Stream(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Stream(pluss::make_note({"mid", "mid", "mid", "mid"}));
  std::cout << Stream::select({low, high}, {small, large}, other).to_string() << "\n";
  return 0;
}
