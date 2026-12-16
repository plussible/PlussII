#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", pluss::series::null, 9.0, pluss::series::null});
  std::cout << mixed.ffill();
  return 0;
}
