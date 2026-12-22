#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}), pluss::make_series({true, false}))}}),
  });
  std::cout << data.nt().titlecase().registry(0) << "\n";
  return 0;
}
