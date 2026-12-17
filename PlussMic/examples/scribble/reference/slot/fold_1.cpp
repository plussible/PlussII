#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto last = data.fold([](const Slot& x) { return x.tail(1); });
  std::cout << last << "\n";
  return 0;
}
