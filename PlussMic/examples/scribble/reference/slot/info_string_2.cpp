#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.info_string() << "\n";
  const auto words = Slot(pluss::make_note({"a"}));
  std::cout << words.info_string() << "\n";
  return 0;
}
