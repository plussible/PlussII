#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull_("none").tabelize().to_string() << "\n";
  std::cout << words.tabelize().to_string() << "\n";
  return 0;
}
