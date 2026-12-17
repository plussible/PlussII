#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"1000000000", "-5"}));
  std::cout << data.cast().duration() << "\n";
  return 0;
}
