#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.9, -1.9}));
  std::cout << data.astype(pluss::ScalarType::Int64) << "\n";
  return 0;
}
