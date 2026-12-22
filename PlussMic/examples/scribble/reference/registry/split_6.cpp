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
    const auto [first, second] = data.split(1.5);
    std::cout << first << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
