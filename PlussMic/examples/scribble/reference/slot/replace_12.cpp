#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 1.5, "fig"});
  std::cout << mixed.replace(1.5, 9.0, pluss::scribble::Policy::series_only);
  return 0;
}
