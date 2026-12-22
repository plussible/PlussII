#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_note({"b", "a", "b"}))},
  });
  pluss::table::EncodeOptions options;
  options.sort_levels = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
  return 0;
}
