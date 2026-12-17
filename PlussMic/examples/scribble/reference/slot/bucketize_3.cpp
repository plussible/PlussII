#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, 2.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, false) << "\n";
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, true) << "\n";
  return 0;
}
