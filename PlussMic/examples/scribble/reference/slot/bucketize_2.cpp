#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {10, 20, 30}) << "\n";
  return 0;
}
