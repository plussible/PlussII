#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({2.0, 3.0, 4.0}));
  std::cout << data.rpow(2.0).tabelize().to_string() << "\n";
  return 0;
}
