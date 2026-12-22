#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_note({"a", "b", "a"})));
  std::cout << data.label().pos("a") << "\n";
  return 0;
}
