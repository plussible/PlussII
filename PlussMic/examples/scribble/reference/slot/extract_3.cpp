#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig=3", "none"}));
  std::cout << data.extract("=([0-9]+)", {"count"}) << "\n";
  return 0;
}
