#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"readings", DataFrame({{"score", Shelf(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Shelf(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).frame("readings") << "\n";
  return 0;
}
