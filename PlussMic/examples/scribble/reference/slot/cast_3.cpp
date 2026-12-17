#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"15/06/2025"}));
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline() << "\n";
  return 0;
}
