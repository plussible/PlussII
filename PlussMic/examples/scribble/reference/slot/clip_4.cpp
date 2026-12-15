#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  try {
    std::cout << Slot(pluss::make_series({1.0, 2.0})).clip(5.0, 1.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
