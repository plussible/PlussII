#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  const auto b = Slot(pluss::make_series({4.0, 5.0, 6.0}));
  std::cout << a.matmul(b).as_series() << "\n";
  return 0;
}
