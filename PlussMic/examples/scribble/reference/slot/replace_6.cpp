#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "apple", "fig"}));
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::make_note({"plum"})).tabelize().to_string() << "\n";
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
