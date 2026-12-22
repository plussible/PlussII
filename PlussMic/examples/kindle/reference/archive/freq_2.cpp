#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Catalog({{"city", Stream(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Stream(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << data.freq(options) << "\n";
  return 0;
}
