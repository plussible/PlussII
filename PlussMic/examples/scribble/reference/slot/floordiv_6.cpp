#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "floordiv(2.0):\n" << data.floordiv(2.0).tabelize().to_string() << "\nfloordiv(-2.0):\n" << data.floordiv(-2.0).tabelize().to_string() << "\n";
  return 0;
}
