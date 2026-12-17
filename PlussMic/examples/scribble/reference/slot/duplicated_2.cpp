#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << "keep first\n" << data.duplicated(true, false) << "\n";
  std::cout << "keep last\n" << data.duplicated(false, true) << "\n";
  std::cout << "keep neither\n" << data.duplicated(false, false) << "\n";
  return 0;
}
