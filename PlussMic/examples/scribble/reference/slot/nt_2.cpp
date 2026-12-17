#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().length() << "\n";
  std::cout << data.nt().starts("f") << "\n";
  return 0;
}
