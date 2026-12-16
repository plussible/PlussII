#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, pluss::series::null, 3.0, "pear", pluss::series::null, 9.0});
  std::cout << mixed.interp(-1, pluss::scribble::Policy::series_only);
  return 0;
}
