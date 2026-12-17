#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.ts(pluss::scribble::Policy::series_only).diff(1) << "\n";
  return 0;
}
