#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"1.5", "2"}));
  std::cout << data.cast().series() << "\n";
  return 0;
}
