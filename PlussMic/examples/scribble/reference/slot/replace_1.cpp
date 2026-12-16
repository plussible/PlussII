#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0}));
  std::cout << data.replace(1.0, 100.0).tabelize().to_string() << "\n";
  return 0;
}
