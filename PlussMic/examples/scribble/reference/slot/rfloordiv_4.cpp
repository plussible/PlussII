#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({7.0, -7.0, 9.5}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rfloordiv(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
