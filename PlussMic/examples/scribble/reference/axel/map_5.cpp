#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  const auto twice = [](const pluss::scribble::SlotValue& value) {
    return pluss::scribble::SlotValue(value.as_series() * 2.0);
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
