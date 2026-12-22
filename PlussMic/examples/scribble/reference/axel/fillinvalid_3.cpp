#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}, {"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.fillinvalid(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  return 0;
}
