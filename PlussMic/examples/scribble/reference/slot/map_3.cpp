#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.0, "fig"});
  const auto twice = [](const pluss::scribble::SlotValue& value) { return pluss::scribble::SlotValue(value.as_series() * 2.0); };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
