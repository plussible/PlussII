#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1"}))},
  });
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
