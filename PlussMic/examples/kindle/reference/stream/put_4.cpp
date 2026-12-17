#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, pluss::series::null).to_string() << "\n";
  return 0;
}
