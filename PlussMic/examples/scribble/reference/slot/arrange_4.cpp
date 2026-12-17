#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(0, 4, pluss::ScalarType::Int64));
  std::cout << data.arrange(false) << "\n";
  return 0;
}
