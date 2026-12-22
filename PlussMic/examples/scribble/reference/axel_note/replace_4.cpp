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
  options.regex = true;
  std::cout << data.nt().replace("[aeiou]", "*", options).registry(0) << "\n";
  return 0;
}
