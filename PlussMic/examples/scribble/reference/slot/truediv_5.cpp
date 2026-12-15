#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto out = data.truediv(0.0);
  std::cout << out.tabelize().to_string() << "\ninfinite: " << (out.nposinf() + out.nneginf()) << ", nan: " << out.nnan() << "\n";
  return 0;
}
