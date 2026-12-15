#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.14159, 2.71828, 1.41421}));
  std::cout << data.round(2).tabelize().to_string() << "\n";
  return 0;
}
