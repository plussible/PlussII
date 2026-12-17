#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto shelf = pluss::table::Shelf(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false})).name("price");
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
