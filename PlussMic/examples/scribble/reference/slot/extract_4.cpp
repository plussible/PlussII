#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.extract("([0-9]+)") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
