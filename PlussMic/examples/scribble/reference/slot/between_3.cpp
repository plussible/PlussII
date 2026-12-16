#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(3.0, 7.0, true, false).tabelize().to_string() << "\n";
  return 0;
}
