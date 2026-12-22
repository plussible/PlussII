#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"readings", Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}})},
      {"places", Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).catalog("readings") << "\n";
  return 0;
}
