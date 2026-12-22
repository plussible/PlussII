#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Raise;
  std::cout << data.cast(options).series().registry(0) << "\n";
  return 0;
}
