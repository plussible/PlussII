#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << data.astype(pluss::ScalarType::Float64) << "\n";
  return 0;
}
