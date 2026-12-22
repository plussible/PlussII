#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"  Accra ", "tema", "KUMASI"}))}}),
      Registry({{"city", Slot(pluss::make_note({"ho", " Tamale"}))}}),
  });
  std::cout << data.nt().titlecase().registry(0) << "\n";
  return 0;
}
