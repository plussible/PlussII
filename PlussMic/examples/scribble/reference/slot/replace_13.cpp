#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "pear"});
  std::cout << mixed.replace(pluss::make_note({"pear"}), pluss::make_note({"plum"}), pluss::scribble::Policy::note_only);
  return 0;
}
