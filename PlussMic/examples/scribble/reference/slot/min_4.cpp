#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto none = Slot(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << "min: " << none.min().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
