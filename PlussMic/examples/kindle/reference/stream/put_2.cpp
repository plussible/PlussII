#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  const auto other = Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  std::cout << data.put(mask, other).to_string() << "\n";
  return 0;
}
