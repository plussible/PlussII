#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-7.0, 7.0}));
  std::cout << "mod(2.0):\n" << data.mod(2.0).tabelize().to_string() << "\nmod(-2.0):\n" << data.mod(-2.0).tabelize().to_string() << "\n";
  return 0;
}
