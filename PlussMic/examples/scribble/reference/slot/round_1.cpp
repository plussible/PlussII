#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1234.5678, 0.4, -0.6}));
  std::cout << data.round().tabelize().to_string() << "\n";
  return 0;
}
