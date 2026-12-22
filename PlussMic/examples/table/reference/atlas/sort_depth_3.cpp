#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
  },
      Shelf(pluss::make_note({"b", "a"})));
  std::cout << data.sort_depth().frame(0) << "\n";
  return 0;
}
