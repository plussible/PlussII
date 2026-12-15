#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({-1.0, 2.0}));
  const auto magnitudes = data.abs();
  std::cout << "original:\n" << data.tabelize().to_string() << "\nabs:\n" << magnitudes.tabelize().to_string() << "\n";
  return 0;
}
