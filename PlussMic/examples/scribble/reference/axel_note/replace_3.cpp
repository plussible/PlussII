#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  pluss::table::TextOptions options;
  options.case_sensitive = false;
  std::cout << data.nt().replace("t", "_", options).registry(0) << "\n";
  return 0;
}
