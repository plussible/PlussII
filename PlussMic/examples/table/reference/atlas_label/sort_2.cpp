#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.label().sort(false).label().values() << "\n";
  return 0;
}
