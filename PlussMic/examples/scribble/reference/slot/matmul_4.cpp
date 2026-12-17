#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.0, "fig", 2.0});
  const auto b = Slot(pluss::make_series({3.0, 4.0, 5.0}));
  std::cout << data.matmul(b, pluss::scribble::Policy::series_only).as_series() << "\n";
  return 0;
}
