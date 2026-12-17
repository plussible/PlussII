#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.describe(false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
