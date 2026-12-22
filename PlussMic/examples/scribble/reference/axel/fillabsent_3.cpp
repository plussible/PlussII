#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}, {"tag", Slot(pluss::make_note({"a"}))}}),
  });
  std::cout << data.fillabsent(pluss::mic::FillValue("n/a")).registry(0) << "\n";
  return 0;
}
