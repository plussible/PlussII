#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, "fig", 1.0, "fig", 2.0});
  std::cout << mixed.duplicated(true, false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
