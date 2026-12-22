#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1"}))},
      {"amt", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << sales.pivot("region", "q", "amt", false) << "\n";
  return 0;
}
