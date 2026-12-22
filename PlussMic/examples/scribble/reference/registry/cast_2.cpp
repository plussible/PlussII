#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1", "x"}))},
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series() << "\n";
  return 0;
}
