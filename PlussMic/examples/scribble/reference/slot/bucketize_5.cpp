#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
