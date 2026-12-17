#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0}));
  std::cout << Stream::from_shelf(shelf, pluss::table::Shelf(pluss::make_note({"mon"}))).to_string() << "\n";
  return 0;
}
