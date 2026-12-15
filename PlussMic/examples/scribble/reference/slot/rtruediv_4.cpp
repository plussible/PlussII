#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({6.0, 7.5, 9.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.rtruediv(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rtruediv: " << e.message() << "\n";
  }
  return 0;
}
