#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", pluss::series::null, 9.0, pluss::series::null});
  std::cout << mixed.fillnull(0.0) << "\n";
  std::cout << mixed.fillnull("none");
  return 0;
}
