#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0, 2.0}));
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
