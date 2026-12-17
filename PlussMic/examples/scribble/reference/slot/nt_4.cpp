#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.nt(pluss::scribble::Policy::note_only).upper() << "\n";
  return 0;
}
