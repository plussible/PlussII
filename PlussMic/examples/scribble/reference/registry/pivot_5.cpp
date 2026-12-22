#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N"}))},
      {"q", Slot(pluss::make_note({"q1", "q1"}))},
      {"amt", Slot(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << sales.pivot("region", "q", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
