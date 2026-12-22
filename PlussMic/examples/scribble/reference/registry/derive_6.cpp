#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.derive("v", "w", "pow3") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
