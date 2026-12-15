#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "rmod(2.0):\n" << data.rmod(2.0).tabelize().to_string() << "\nrmod(-2.0):\n" << data.rmod(-2.0).tabelize().to_string() << "\n";
  return 0;
}
