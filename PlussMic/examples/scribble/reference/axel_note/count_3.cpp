#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"Banana", "apple"}))}}),
  });
  pluss::table::TextOptions options;
  options.case_sensitive = false;
  std::cout << data.nt().count("a", options).registry(0) << "\n";
  return 0;
}
