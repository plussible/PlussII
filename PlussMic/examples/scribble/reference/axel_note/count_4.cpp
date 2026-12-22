#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"a1b22", "c3"}))}}),
  });
  pluss::table::TextOptions options;
  options.regex = true;
  std::cout << data.nt().count("[0-9]+", options).registry(0) << "\n";
  return 0;
}
