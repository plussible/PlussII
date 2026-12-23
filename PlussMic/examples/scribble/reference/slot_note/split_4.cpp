#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b;c", "d;e", "f"}));
  std::cout << data.nt().split("[-;]", {.regex = true, .prefix = "p"}) << "\n";
  return 0;
}
