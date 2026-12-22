#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth(false).label().values() << "\n";
  return 0;
}
