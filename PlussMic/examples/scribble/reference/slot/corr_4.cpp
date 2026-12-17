#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0}));
  std::cout << "corr: " << x.corr(x) << "\n";
  return 0;
}
