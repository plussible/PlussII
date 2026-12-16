#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(7.0, 3.0, true).tabelize().to_string() << "\n";
  return 0;
}
