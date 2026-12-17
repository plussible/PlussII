#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({true, false}), pluss::make_series({true, false}));
  const auto none = Slot(pluss::make_series({true, false}), pluss::make_series({false, false}));
  std::cout << "with a gap: " << gaps.all().to_int() << "\n";
  std::cout << "nothing present: " << none.all().to_int() << "\n";
  return 0;
}
