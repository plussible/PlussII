#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"caf\u00e9"}))}}),
  });
  std::cout << data.nt().normalize(pluss::table::UnicodeForm::NFD).nt().length().registry(0) << "\n";
  return 0;
}
