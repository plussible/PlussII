#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({true, false, true, false}));
  const auto b = Slot(pluss::make_series({true, true, false, false}));
  std::cout << a.land(b).tabelize().to_string() << "\n";
  return 0;
}
