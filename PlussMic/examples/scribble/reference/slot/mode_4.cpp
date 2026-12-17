#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true}));
  std::cout << flags.mode();
  return 0;
}
