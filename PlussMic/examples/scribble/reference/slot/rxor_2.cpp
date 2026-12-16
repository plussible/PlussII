#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto above = data.gt(2.0);
  const auto below = data.lt(8.0);
  std::cout << above.rxor(below).tabelize().to_string() << "\n";
  return 0;
}
