#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "covar: " << x.covar(y).to_dbl() << "\n";
  std::cout << "of x with itself: " << x.covar(x).to_dbl() << "\n";
  std::cout << "var of x: " << x.var().to_dbl() << "\n";
  return 0;
}
