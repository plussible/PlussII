#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().partition("-") << "\n";
  return 0;
}
