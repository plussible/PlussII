#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"3", "pear"}));
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series() << "\n";
  return 0;
}
