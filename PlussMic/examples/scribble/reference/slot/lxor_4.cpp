#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto a = Slot(pluss::make_series({true, false, true, false}));
  const auto shorter = Slot(pluss::make_series({true, false}));
  try {
    std::cout << a.lxor(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
