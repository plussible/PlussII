#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().partition("-", "piece") << "\n";
  return 0;
}
