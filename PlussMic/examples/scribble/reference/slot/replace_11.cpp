#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    std::cout << data.replace(pluss::make_series({1.0, 2.0}), pluss::make_series({0.0})).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
