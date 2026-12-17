#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0}), pluss::make_series({false}));
  std::cout << std::boolalpha << data.empty() << "\n";
  return 0;
}
