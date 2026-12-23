#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"red|blue", "blue", "green|red"}));
  std::cout << data.nt().indicate("|", "is_") << "\n";
  return 0;
}
