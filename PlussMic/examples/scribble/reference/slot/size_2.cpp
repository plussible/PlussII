#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.size() << " " << data.head(0).size() << "\n";
  return 0;
}
