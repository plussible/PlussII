#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(std::string_view("unknown")).frame(0) << "\n";
  return 0;
}
