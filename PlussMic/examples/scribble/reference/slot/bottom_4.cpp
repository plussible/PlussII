#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.bottom(2, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
