#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_note({"b", "a", "b"}))},
  });
  std::cout << sales.factor("q", false, true) << "\n";
  return 0;
}
