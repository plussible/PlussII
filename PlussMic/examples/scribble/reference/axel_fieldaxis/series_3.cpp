#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra"}))}}),
  });
  std::cout << data.fieldaxis().series().registry(0).nfields() << "\n";
  return 0;
}
