#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({1.0, 2.0, 2.0, 0.0, 0.0, 0.0}), pluss::make_series({true, true, true, false, false, false}));
  std::cout << gaps.mode();
  std::cout << gaps.mode(false);
  return 0;
}
