#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Registry({{"city", Slot(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Slot(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << data.freq(options).registry(0) << "\n";
  return 0;
}
