#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  const auto flags = data.duplicated();
  std::cout << data.filter(flags.as_series().logical_not()) << "\n";
  return 0;
}
