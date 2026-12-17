#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0}));
  data.push_(pluss::make_series({3.0}));
  std::cout << data << "\n";
  return 0;
}
